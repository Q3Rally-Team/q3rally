/*
 * Native Q3Rally Paintshop gallery. Distributed under GPL-2.0-or-later.
 */
#ifndef Q3RALLY_PAINTSHOP_GALLERY_H
#define Q3RALLY_PAINTSHOP_GALLERY_H

#define GALLERY_PAGE_SIZE 4
#define GALLERY_ID_SIZE 16
#define GALLERY_NAME_SIZE 33

typedef enum {
	GALLERY_PUBLIC,
	GALLERY_MINE,
	GALLERY_PUBLISH,
	GALLERY_REMOVE,
	GALLERY_POLL,
	GALLERY_PREVIEW,
	GALLERY_INSTALL,
	GALLERY_CLOSE
} galleryAction_t;

typedef enum {
	GALLERY_IDLE,
	GALLERY_LOADING,
	GALLERY_READY,
	GALLERY_PUBLISHED,
	GALLERY_REMOVED,
	GALLERY_AUTH_REQUIRED,
	GALLERY_RATE_LIMITED,
	GALLERY_REJECTED,
	GALLERY_UNAVAILABLE
} galleryStatus_t;

typedef struct {
	char id[GALLERY_ID_SIZE];
	char name[GALLERY_NAME_SIZE], author[GALLERY_NAME_SIZE], vehicle[32];
	char padding[2]; /* q3lcc rounds the record stride up to a word. */
} galleryEntry_t;

typedef struct {
	galleryStatus_t status;
	char next[GALLERY_ID_SIZE];
	int count;
	galleryEntry_t entries[GALLERY_PAGE_SIZE];
} galleryPage_t;

#endif
