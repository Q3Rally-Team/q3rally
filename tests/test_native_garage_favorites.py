import pathlib
import shutil
import subprocess
import tempfile

ROOT = pathlib.Path(__file__).resolve().parents[1]


def test_profile_settings_keep_favorites_and_plate_after_garage_handoff():
    source = (ROOT / "engine/code/q3_ui/ui_playersettings.c").read_text()

    def function(name):
        start = source.index("static ", source.index(name) - 30)
        return source[start:source.index("\n}", start) + 2]

    harness = r"""
#include <assert.h>
#include <stdio.h>
#include <string.h>
typedef int qboolean;
#define qtrue 1
#define qfalse 0
#define MAX_QPATH 64
#define PROFILE_MAX_FAVORITE_CARS 4
#define Com_sprintf snprintf
#define Com_Memset memset
#define Q_strncpyz(dst,src,size) snprintf(dst,size,"%s",src)
typedef struct {char model[64],skin[64],rim[64],head[64],plate[64];} favorite_t;
typedef struct {favorite_t favoriteCars[4];} profile_info_t;
static qboolean PlayerSettings_TryProfileFavorite(const char *name,char *model,char *skin,char *rim,char *head) {
    if(strcmp(name,"favoritecar1")) return qfalse;
    strcpy(model,"viper"); strcpy(skin,"rally27"); strcpy(rim,"svt_cobra"); strcpy(head,"doom");
    return qtrue;
}
static qboolean GetValuesFromFavorite(const char *name,char *model,char *skin,char *rim,char *head) {
    return qtrue;
}
""" + function("PlayerSettings_GetFavoriteValues(") + "\n" + function("PlayerSettings_CopyFavoritesToProfile(")
    harness += r"""
int main(void) {
    profile_info_t info={0};
    strcpy(info.favoriteCars[0].plate,"usa_california");
    PlayerSettings_CopyFavoritesToProfile(&info);
    assert(!strcmp(info.favoriteCars[0].model,"viper"));
    assert(!strcmp(info.favoriteCars[0].skin,"rally27"));
    assert(!strcmp(info.favoriteCars[0].plate,"usa_california"));
    assert(!info.favoriteCars[1].model[0]);
}
"""
    compiler = shutil.which("gcc") or "C:/msys64/mingw64/bin/gcc.exe"
    with tempfile.TemporaryDirectory(dir=ROOT / "tests") as directory:
        sourcefile = pathlib.Path(directory) / "settings.c"
        binary = pathlib.Path(directory) / "settings.exe"
        sourcefile.write_text(harness)
        subprocess.run([compiler, str(sourcefile), "-o", str(binary)], check=True)
        subprocess.run([str(binary)], check=True, timeout=5)



def test_native_bay_save_uses_active_profile_and_preserves_other_slots():
    source = (ROOT / "engine/code/q3_ui/ui_rally_profiles.c").read_text()
    start = source.index("qboolean UI_Profile_GetFavorite(")
    end = source.index("/* The web editor uses", start)
    functions = source[start:end]
    harness = r"""
#include <assert.h>
#include <stdio.h>
#include <string.h>
#define PROFILE_MAX_FAVORITE_CARS 4
typedef int qboolean;
#define qtrue 1
#define qfalse 0
typedef struct {char model[64],skin[64],rim[64],head[64],plate[64];} profile_favorite_car_t;
typedef struct {profile_favorite_car_t favoriteCars[4];} profile_info_t;
static profile_info_t active;
static qboolean profileActive = qtrue, allowSave = qtrue;
static int writes, cvarUpdates;
static const profile_info_t *UI_Profile_GetActiveInfo(void) {return profileActive ? &active : NULL;}
static qboolean UI_Profile_ParseFavoriteCvar(int slot, profile_favorite_car_t *out) {
    if (slot != 1) return qfalse;
    strcpy(out->model,"camaro");
    strcpy(out->skin,"red");
    return qtrue;
}
static qboolean UI_CarUnlocked(const char *model) {return strcmp(model,"locked") != 0;}
static qboolean UI_SkinUnlocked(const char *skin) {return strcmp(skin,"locked") != 0;}
static qboolean UI_Profile_SaveActiveInfo(const profile_info_t *info) {
    if (!allowSave) return qfalse;
    active = *info;
    writes++;
    return qtrue;
}
static void UI_Profile_SetFavoriteCvars(const profile_info_t *info) {cvarUpdates++;}
""" + functions + r"""
int main(void) {
    profile_favorite_car_t saved = {"alpine","red","svt_cobra","doom","usa_california"}, read = {0};
    strcpy(active.favoriteCars[0].model,"viper");
    strcpy(active.favoriteCars[0].skin,"blue");
    assert(!UI_Profile_GetFavorite(1,&read));
    assert(UI_Profile_SaveFavorite(3,&saved));
    assert(writes==1 && cvarUpdates==1);
    assert(UI_Profile_GetFavorite(3,&read));
    assert(!memcmp(&saved,&read,sizeof(saved)));
    assert(!strcmp(active.favoriteCars[0].model,"viper"));
    strcpy(saved.skin,"locked");
    assert(!UI_Profile_SaveFavorite(3,&saved));
    strcpy(saved.skin,"green");
    allowSave = qfalse;
    assert(!UI_Profile_SaveFavorite(3,&saved));
    assert(writes==1 && cvarUpdates==1);
    assert(!strcmp(active.favoriteCars[3].skin,"red"));
    profileActive = qfalse;
    assert(!UI_Profile_SaveFavorite(3,&saved));
    assert(UI_Profile_GetFavorite(1,&read));
    assert(!strcmp(read.model,"camaro"));
    assert(!UI_Profile_GetFavorite(4,&read));
}
"""
    compiler = shutil.which("gcc") or "C:/msys64/mingw64/bin/gcc.exe"
    with tempfile.TemporaryDirectory(dir=ROOT / "tests") as directory:
        sourcefile = pathlib.Path(directory) / "favorites.c"
        binary = pathlib.Path(directory) / "favorites.exe"
        sourcefile.write_text(harness)
        subprocess.run([compiler, str(sourcefile), "-o", str(binary)], check=True)
        subprocess.run([str(binary)], check=True, timeout=5)
