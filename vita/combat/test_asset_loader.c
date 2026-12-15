#include "asset_loader.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static void expect(bool condition, const char *what)
{
    if (!condition) {
        fprintf(stderr, "FAIL: %s\n", what);
        exit(1);
    }
}

static void test_parse_manifest_slots(void)
{
    const char *manifest = "{\"format\":\"test\",\"slots\":["
        "{\"slot\":\"character.fox\",\"file\":\"Fox.png\",\"width\":32},"
        "{\"slot\":\"character.cl4nk\",\"file\":\"Clank1.png\",\"width\":16}],"
        "\"fallbacks\":[{\"slot\":\"character.sir_oofie\",\"reason\":\"no art\"}]}";
    AssetEntry entries[10];
    int count = asset_parse_manifest(manifest, strlen(manifest), entries, 10);
    expect(count == 2, "two resolved slots");
    expect(strcmp(entries[0].slot, "character.fox") == 0, "first slot");
    expect(strcmp(entries[0].file, "Fox.png") == 0, "first file");
    expect(strcmp(entries[1].slot, "character.cl4nk") == 0, "second slot");
}

static void test_parse_manifest_skips_fallbacks(void)
{
    const char *manifest = "{\"slots\":[],\"fallbacks\":["
        "{\"slot\":\"character.sir_oofie\",\"reason\":\"no art\"},"
        "{\"slot\":\"enemy.normal\",\"reason\":\"pool\"}]}";
    AssetEntry entries[10];
    int count = asset_parse_manifest(manifest, strlen(manifest), entries, 10);
    expect(count == 0, "no resolved slots");
}

static void test_parse_manifest_malformed(void)
{
    const char *manifest = "not json at all";
    AssetEntry entries[10];
    int count = asset_parse_manifest(manifest, strlen(manifest), entries, 10);
    expect(count == 0, "malformed returns zero");
}

static void test_parse_manifest_truncated(void)
{
    const char *manifest = "{\"slots\":[{\"slot\":\"character.fox\",\"file\":\"Fox.png\"";
    AssetEntry entries[10];
    int count = asset_parse_manifest(manifest, strlen(manifest), entries, 10);
    expect(count == 0, "truncated returns zero");
}

// Pretty-printed manifests put a space after every colon; the value parser must
// skip it or parse_string sees a space where it expects a quote.
static void test_parse_manifest_whitespace_after_colon(void)
{
    const char *manifest = "{\n  \"slots\": [\n    {\n      \"slot\": \"character.fox\",\n"
        "      \"file\": \"Fox.png\"\n    }\n  ]\n}";
    AssetEntry entries[10];
    int count = asset_parse_manifest(manifest, strlen(manifest), entries, 10);
    expect(count == 1, "one resolved slot");
    expect(strcmp(entries[0].slot, "character.fox") == 0, "slot survives indentation");
    expect(strcmp(entries[0].file, "Fox.png") == 0, "file survives indentation");
}

int main(void)
{
    test_parse_manifest_slots();
    test_parse_manifest_skips_fallbacks();
    test_parse_manifest_malformed();
    test_parse_manifest_truncated();
    test_parse_manifest_whitespace_after_colon();
    printf("test_asset_loader: ok\n");
    return 0;
}