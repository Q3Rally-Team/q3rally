#include "client.h"
#include "cl_showroom_weather.h"
#include "../qcommon/json.h"
#include "../qcommon/showroom_weather.h"

#include <ctype.h>

#define WEATHER_REFRESH_MS (30u * 60u * 1000u)
#define WEATHER_RETRY_MS   (5u * 60u * 1000u)
#define WEATHER_LOCATION_SIZE 64

static cvar_t *weatherMode;
static cvar_t *weatherLocation;

#ifdef USE_CURL
static struct {
	CURL *easy;
	CURLM *multi;
	char location[WEATHER_LOCATION_SIZE];
	char displayPlace[96];
	char url[512];
	char response[8192];
	size_t length;
	int lat100, lon100;
	qboolean located;
	unsigned int attemptTime, delay;
} weather;
#endif

void CL_ShowroomWeather_Register( void ) {
	weatherMode = Cvar_Get( "ui_showroomMode", "seasons", CVAR_ARCHIVE );
	weatherLocation = Cvar_Get( "ui_showroomLocation", "", CVAR_ARCHIVE );
	Cvar_Get( "cl_showroomWeather", "0", CVAR_ROM | CVAR_PROTECTED );
	Cvar_Get( "cl_showroomWeatherNight", "0", CVAR_ROM | CVAR_PROTECTED );
	Cvar_Get( "cl_showroomWeatherStatus", "", CVAR_ROM | CVAR_PROTECTED );
}

static void CL_ShowroomWeather_Publish( showroomWeather_t condition, qboolean night, const char *status ) {
	Cvar_SetValue( "cl_showroomWeather", condition );
	Cvar_SetValue( "cl_showroomWeatherNight", night );
	Cvar_Set( "cl_showroomWeatherStatus", status );
}

#ifdef USE_CURL
static void CL_ShowroomWeather_Close( void ) {
	if ( weather.multi && weather.easy ) qcurl_multi_remove_handle( weather.multi, weather.easy );
	if ( weather.easy ) qcurl_easy_cleanup( weather.easy );
	if ( weather.multi ) qcurl_multi_cleanup( weather.multi );
	weather.easy = NULL;
	weather.multi = NULL;
}

static size_t CL_ShowroomWeather_Write( void *data, size_t size, size_t count, void *unused ) {
	size_t bytes = size * count;
	(void)unused;
	if ( bytes >= sizeof( weather.response ) - weather.length ) return 0;
	memcpy( weather.response + weather.length, data, bytes );
	weather.length += bytes;
	weather.response[weather.length] = '\0';
	return bytes;
}

static qboolean CL_ShowroomWeather_Number( const char *object, const char *end, const char *key, double *out ) {
	char buffer[48], *tail;
	const char *value = JSON_ObjectGetNamedValue( object, end, key );
	if ( !value || JSON_ValueGetType( value, end ) != JSONTYPE_VALUE ||
	     !JSON_ValueGetString( value, end, buffer, sizeof( buffer ) ) ||
	     ( buffer[0] != '-' && ( buffer[0] < '0' || buffer[0] > '9' ) ) ) return qfalse;
	*out = strtod( buffer, &tail );
	return tail != buffer && !*tail && isfinite( *out );
}

static qboolean CL_ShowroomWeather_ReadLocation( const char *end ) {
	const char *results = JSON_ObjectGetNamedValue( weather.response, end, "results" );
	const char *first = JSON_ArrayGetFirstValue( results, end );
	double lat, lon;
	char name[56], region[40], country[8];

	if ( !CL_ShowroomWeather_Number( first, end, "latitude", &lat ) ||
	     !CL_ShowroomWeather_Number( first, end, "longitude", &lon ) ||
	     lat < -90 || lat > 90 || lon < -180 || lon > 180 ) return qfalse;

	/* The API gets city-level coordinates rounded to about a kilometre. */
	weather.lat100 = (int)( lat * 100 + ( lat < 0 ? -0.5 : 0.5 ) );
	weather.lon100 = (int)( lon * 100 + ( lon < 0 ? -0.5 : 0.5 ) );
	name[0] = region[0] = country[0] = '\0';
	JSON_ValueGetString( JSON_ObjectGetNamedValue( first, end, "name" ), end, name, sizeof( name ) );
	JSON_ValueGetString( JSON_ObjectGetNamedValue( first, end, "admin1" ), end, region, sizeof( region ) );
	JSON_ValueGetString( JSON_ObjectGetNamedValue( first, end, "country_code" ), end, country, sizeof( country ) );
	Q_CleanStr( name );
	Q_CleanStr( region );
	Q_CleanStr( country );
	Com_sprintf( weather.displayPlace, sizeof( weather.displayPlace ), "%s%s%s%s%s",
	             name[0] ? name : weather.location, region[0] && Q_stricmp( name, region ) ? ", " : "",
	             Q_stricmp( name, region ) ? region : "", country[0] ? ", " : "", country );
	return qtrue;
}

static showroomWeather_t CL_ShowroomWeather_Condition( int code ) {
	switch ( code ) {
	case 0: return SHOWROOM_WEATHER_CLEAR;
	case 1: case 2: case 3: return SHOWROOM_WEATHER_CLOUD;
	case 45: case 48: return SHOWROOM_WEATHER_FOG;
	case 71: case 73: case 75: case 77: case 85: case 86: return SHOWROOM_WEATHER_SNOW;
	case 51: case 53: case 55: case 56: case 57: case 61: case 63: case 65:
	case 66: case 67: case 80: case 81: case 82: return SHOWROOM_WEATHER_RAIN;
	case 95: case 96: case 99: return SHOWROOM_WEATHER_STORM;
	default: return SHOWROOM_WEATHER_NONE;
	}
}

static void CL_ShowroomWeather_ReadCurrent( const char *end ) {
	static const char *const labels[] = { "", "Clear", "Cloudy", "Fog", "Rain", "Snow", "Thunderstorm" };
	const char *current = JSON_ObjectGetNamedValue( weather.response, end, "current" );
	showroomWeather_t condition;
	double code, day;

	if ( !CL_ShowroomWeather_Number( current, end, "weather_code", &code ) ||
	     !CL_ShowroomWeather_Number( current, end, "is_day", &day ) ||
	     code < 0 || code > 99 || code != (int)code || ( day != 0 && day != 1 ) ||
	     !( condition = CL_ShowroomWeather_Condition( (int)code ) ) ) {
		CL_ShowroomWeather_Publish( SHOWROOM_WEATHER_NONE, qfalse, "Weather unavailable. Using seasons." );
		return;
	}

	weather.delay = WEATHER_REFRESH_MS;
	CL_ShowroomWeather_Publish( condition, day == 0,
	                           va( "%s - %s%s (Open-Meteo)", weather.displayPlace, labels[condition],
	                               day == 0 ? " at night" : "" ) );
}

/* Accept a city or postal code with an optional country suffix, e.g. Bonn, DE. */
static qboolean CL_ShowroomWeather_GeocodeURL( void ) {
	const unsigned char *p = (const unsigned char *)weather.location;
	char encoded[6 * WEATHER_LOCATION_SIZE], country[3] = "";
	char *out = encoded;
	static const char hex[] = "0123456789ABCDEF";
	int length = 0;

	while ( *p == ' ' ) p++;
	while ( *p && *p != ',' ) {
		unsigned char c = *p++;
		if ( c < 32 || ( c >= 127 && c < 160 ) || c == '"' || c == ';' || c == '\\' ) return qfalse;
		if ( c != ' ' ) length++;
		if ( ( c >= 'A' && c <= 'Z' ) || ( c >= 'a' && c <= 'z' ) || ( c >= '0' && c <= '9' ) ||
		     c == '-' || c == '.' || c == '_' || c == '~' ) {
			*out++ = c;
		} else {
			/* The menu font and text fields use Latin-1. The endpoint expects UTF-8. */
			if ( c >= 160 ) {
				unsigned char lead = 0xc0 | ( c >> 6 );
				*out++ = '%';
				*out++ = hex[lead >> 4];
				*out++ = hex[lead & 15];
				c = 0x80 | ( c & 63 );
			}
			*out++ = '%';
			*out++ = hex[c >> 4];
			*out++ = hex[c & 15];
		}
	}
	*out = '\0';
	if ( length < 2 ) return qfalse;
	if ( *p == ',' ) {
		p++;
		while ( *p == ' ' ) p++;
		if ( !p[0] || !p[1] || !isalpha( p[0] ) || !isalpha( p[1] ) ) return qfalse;
		country[0] = toupper( p[0] );
		country[1] = toupper( p[1] );
		p += 2;
		while ( *p == ' ' ) p++;
		if ( *p ) return qfalse;
	}
	Com_sprintf( weather.url, sizeof( weather.url ),
	             "https://geocoding-api.open-meteo.com/v1/search?name=%s&count=1&language=en%s%s",
	             encoded, country[0] ? "&countryCode=" : "", country );
	return qtrue;
}

static qboolean CL_ShowroomWeather_Start( void ) {
	CURLcode options;
	if ( !CL_cURL_Init() ) return qfalse;
	weather.easy = qcurl_easy_init();
	weather.multi = qcurl_multi_init();
	if ( !weather.easy || !weather.multi ) return qfalse;
	weather.length = 0;
	weather.response[0] = '\0';
	options  = qcurl_easy_setopt( weather.easy, CURLOPT_URL, weather.url );
	options |= qcurl_easy_setopt( weather.easy, CURLOPT_WRITEFUNCTION, CL_ShowroomWeather_Write );
	options |= qcurl_easy_setopt( weather.easy, CURLOPT_NOSIGNAL, 1L );
	options |= qcurl_easy_setopt( weather.easy, CURLOPT_CONNECTTIMEOUT, 5L );
	options |= qcurl_easy_setopt( weather.easy, CURLOPT_TIMEOUT, 10L );
	options |= qcurl_easy_setopt( weather.easy, CURLOPT_USERAGENT, PRODUCT_NAME "/" PRODUCT_VERSION );
	return options == CURLE_OK && qcurl_multi_add_handle( weather.multi, weather.easy ) == CURLM_OK;
}

static void CL_ShowroomWeather_Failed( void ) {
	CL_ShowroomWeather_Close();
	CL_ShowroomWeather_Publish( SHOWROOM_WEATHER_NONE, qfalse, "Weather unavailable. Using seasons." );
}
#endif

void CL_ShowroomWeather_Shutdown( void ) {
#ifdef USE_CURL
	CL_ShowroomWeather_Close();
	memset( &weather, 0, sizeof( weather ) );
#endif
	if ( weatherMode ) CL_ShowroomWeather_Publish( SHOWROOM_WEATHER_NONE, qfalse, "" );
}

void CL_ShowroomWeather_Frame( void ) {
#ifdef USE_CURL
	unsigned int now = Sys_Milliseconds();
	int running, messages;
	CURLMsg *msg;
#endif
	if ( !weatherMode || !weatherLocation ) return;
	if ( Q_stricmp( weatherMode->string, "live" ) || clc.state != CA_DISCONNECTED || com_sv_running->integer ) {
#ifdef USE_CURL
		if ( weather.location[0] || weather.multi ) CL_ShowroomWeather_Shutdown();
#endif
		if ( Cvar_VariableString( "cl_showroomWeatherStatus" )[0] ) CL_ShowroomWeather_Shutdown();
		return;
	}

	if ( !weatherLocation->string[0] || strlen( weatherLocation->string ) >= WEATHER_LOCATION_SIZE ) {
#ifdef USE_CURL
		if ( weather.location[0] || weather.multi ) CL_ShowroomWeather_Shutdown();
#endif
		CL_ShowroomWeather_Publish( SHOWROOM_WEATHER_NONE, qfalse, "Save a city or postal code to use live weather." );
		return;
	}

#ifndef USE_CURL
	CL_ShowroomWeather_Publish( SHOWROOM_WEATHER_NONE, qfalse, "Live weather is unavailable in this build. Using seasons." );
#else
	if ( strcmp( weather.location, weatherLocation->string ) ) {
		CL_ShowroomWeather_Shutdown();
		Q_strncpyz( weather.location, weatherLocation->string, sizeof( weather.location ) );
	}

	if ( !weather.multi ) {
		if ( now - weather.attemptTime < weather.delay ) return;
		weather.attemptTime = now;
		weather.delay = WEATHER_RETRY_MS;
		if ( weather.located ) {
			Com_sprintf( weather.url, sizeof( weather.url ),
			             "https://api.open-meteo.com/v1/forecast?latitude=%s%d.%02d&longitude=%s%d.%02d&current=weather_code,is_day",
			             weather.lat100 < 0 ? "-" : "", abs( weather.lat100 ) / 100, abs( weather.lat100 ) % 100,
			             weather.lon100 < 0 ? "-" : "", abs( weather.lon100 ) / 100, abs( weather.lon100 ) % 100 );
		} else if ( !CL_ShowroomWeather_GeocodeURL() ) {
			CL_ShowroomWeather_Publish( SHOWROOM_WEATHER_NONE, qfalse, "Enter a city or postal code, optionally followed by a country code." );
			return;
		}
		if ( !CL_ShowroomWeather_Start() ) {
			CL_ShowroomWeather_Failed();
		} else if ( !Cvar_VariableIntegerValue( "cl_showroomWeather" ) ) {
			CL_ShowroomWeather_Publish( SHOWROOM_WEATHER_NONE, qfalse, "Contacting Open-Meteo. Using seasons in the meantime." );
		}
		return;
	}

	if ( qcurl_multi_perform( weather.multi, &running ) != CURLM_OK ) {
		CL_ShowroomWeather_Failed();
		return;
	}
	while ( ( msg = qcurl_multi_info_read( weather.multi, &messages ) ) != NULL ) {
		long status = 0;
		if ( msg->msg != CURLMSG_DONE || msg->easy_handle != weather.easy ) continue;
		qcurl_easy_getinfo( weather.easy, CURLINFO_RESPONSE_CODE, &status );
		if ( msg->data.result != CURLE_OK || status != 200 ) {
			CL_ShowroomWeather_Failed();
			return;
		}
		CL_ShowroomWeather_Close();
		if ( weather.located ) {
			CL_ShowroomWeather_ReadCurrent( weather.response + weather.length );
		} else if ( CL_ShowroomWeather_ReadLocation( weather.response + weather.length ) ) {
			weather.located = qtrue;
			weather.delay = 0; /* Request the current conditions next frame. */
		} else {
			CL_ShowroomWeather_Publish( SHOWROOM_WEATHER_NONE, qfalse, "Location not found. Try a city or postal code with a country code." );
		}
		return;
	}
	if ( !running ) CL_ShowroomWeather_Failed();
#endif
}
