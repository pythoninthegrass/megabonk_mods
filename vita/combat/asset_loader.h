#ifndef ASSET_LOADER_H
#define ASSET_LOADER_H

#include <stdbool.h>
#include <stddef.h>

// Default user-supplied asset directory on the Vita filesystem. The frozen
// manifest lives at <dir>/asset_manifest.json and each slot's file resolves
// relative to <dir>.
#define ASSET_DEFAULT_DIR "ux0:data/megabonk/art"
#define ASSET_MANIFEST_NAME "asset_manifest.json"
#define ASSET_SLOT_LEN 64
#ifdef COMBAT_OFFLINE
// Room for the planned sprite set of docs/vita-offline.md.
#define ASSET_SPRITE_CAPACITY 256
#else
#define ASSET_SPRITE_CAPACITY 32
#endif

// One resolved slot from the frozen manifest.
typedef struct {
    char slot[ASSET_SLOT_LEN];
    char file[ASSET_SLOT_LEN];
} AssetEntry;

// A decoded sprite ready for texture upload.
typedef struct {
    char slot[ASSET_SLOT_LEN];
    unsigned width;
    unsigned height;
    unsigned char *pixels;
} SpriteTexture;

// Parse the frozen "megabonk-vita-asset-manifest/v1" JSON, copying resolved
// slots into entries (fallbacks are skipped). Returns the count written, or 0
// on malformed or truncated input. Never writes past capacity.
int asset_parse_manifest(const char *json, size_t len, AssetEntry *entries, int capacity);

// Decode one PNG file into out. Returns true on success; out->pixels is owned
// by the caller.
bool asset_decode_file(const char *path, SpriteTexture *out);

#ifdef COMBAT_OFFLINE
typedef bool (*AssetWanted)(const char *slot, void *context);
typedef void (*AssetUpload)(const SpriteTexture *sprite, void *context);

// Decode each wanted slot of <dir>/<ASSET_MANIFEST_NAME> in turn, hand it to upload and free it before the next.
// Missing files are logged and skipped. Returns the number handed over.
int asset_loader_stream(const char *dir, AssetWanted wanted, AssetUpload upload, void *context);
#else
// Load <dir>/<ASSET_MANIFEST_NAME> and decode every referenced sprite into the
// internal table. Missing files are logged and skipped without aborting.
// Returns the number of sprites loaded, or 0 if the directory or manifest is
// absent so the caller can fall back to graybox geometry.
int asset_loader_load(const char *dir);

// Find a decoded sprite by slot name, or NULL.
const SpriteTexture *asset_loader_find(const char *slot);

// Release the pixel buffers held by the internal table.
void asset_loader_free(void);

#endif

#endif