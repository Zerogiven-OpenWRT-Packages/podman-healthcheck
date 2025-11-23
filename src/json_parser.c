/**
 * @file json_parser.c
 * @brief JSON parsing utilities implementation
 * @author CSoellinger
 * @date 2025
 * @license Apache License v2
 */

#include "include/json_parser.h"
#include <stdio.h>
#include <string.h>

/* Parse JSON string into object */
json_object *json_parse_string(const char *json_str)
{
    if (!json_str) {
        fprintf(stderr, "ERROR: NULL JSON string\n");
        return NULL;
    }

    json_object *obj = json_tokener_parse(json_str);
    if (!obj) {
        fprintf(stderr, "ERROR: Failed to parse JSON: %s\n", json_str);
        return NULL;
    }

    return obj;
}

/* Get string value by key with default */
const char *json_get_string(json_object *obj, const char *key, const char *default_val)
{
    json_object *val_obj;

    if (!obj || !key) {
        return default_val;
    }

    if (!json_object_object_get_ex(obj, key, &val_obj)) {
        return default_val;
    }

    if (!json_object_is_type(val_obj, json_type_string)) {
        return default_val;
    }

    const char *str = json_object_get_string(val_obj);
    return str ? str : default_val;
}

/* Get int value by key with default */
int json_get_int(json_object *obj, const char *key, int default_val)
{
    json_object *val_obj;

    if (!obj || !key) {
        return default_val;
    }

    if (!json_object_object_get_ex(obj, key, &val_obj)) {
        return default_val;
    }

    if (!json_object_is_type(val_obj, json_type_int)) {
        return default_val;
    }

    return json_object_get_int(val_obj);
}

/* Get int64 value by key with default */
int64_t json_get_int64(json_object *obj, const char *key, int64_t default_val)
{
    json_object *val_obj;

    if (!obj || !key) {
        return default_val;
    }

    if (!json_object_object_get_ex(obj, key, &val_obj)) {
        return default_val;
    }

    if (!json_object_is_type(val_obj, json_type_int)) {
        return default_val;
    }

    return json_object_get_int64(val_obj);
}

/* Get bool value by key with default */
bool json_get_bool(json_object *obj, const char *key, bool default_val)
{
    json_object *val_obj;

    if (!obj || !key) {
        return default_val;
    }

    if (!json_object_object_get_ex(obj, key, &val_obj)) {
        return default_val;
    }

    if (!json_object_is_type(val_obj, json_type_boolean)) {
        return default_val;
    }

    return json_object_get_boolean(val_obj);
}

/* Get nested object by key */
json_object *json_get_object(json_object *obj, const char *key)
{
    json_object *val_obj;

    if (!obj || !key) {
        return NULL;
    }

    if (!json_object_object_get_ex(obj, key, &val_obj)) {
        return NULL;
    }

    if (!json_object_is_type(val_obj, json_type_object)) {
        return NULL;
    }

    return val_obj;
}

/* Get array by key */
json_object *json_get_array(json_object *obj, const char *key)
{
    json_object *val_obj;

    if (!obj || !key) {
        return NULL;
    }

    if (!json_object_object_get_ex(obj, key, &val_obj)) {
        return NULL;
    }

    if (!json_object_is_type(val_obj, json_type_array)) {
        return NULL;
    }

    return val_obj;
}

/* Check if key exists in object */
bool json_has_key(json_object *obj, const char *key)
{
    if (!obj || !key) {
        return false;
    }

    return json_object_object_get_ex(obj, key, NULL);
}

/* Get array length */
size_t json_array_length(json_object *array)
{
    if (!array || !json_object_is_type(array, json_type_array)) {
        return 0;
    }

    return json_object_array_length(array);
}

/* Get array element by index */
json_object *json_array_get(json_object *array, size_t index)
{
    if (!array || !json_object_is_type(array, json_type_array)) {
        return NULL;
    }

    size_t len = json_object_array_length(array);
    if (index >= len) {
        return NULL;
    }

    return json_object_array_get_idx(array, index);
}
