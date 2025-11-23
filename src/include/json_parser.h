/**
 * @file json_parser.h
 * @brief JSON parsing utilities for Podman API responses
 * @author CSoellinger
 * @date 2025
 * @license Apache License v2
 */

#ifndef JSON_PARSER_H
#define JSON_PARSER_H

#include <json-c/json.h>
#include <stdbool.h>

/**
 * @brief Parse JSON string into json_object
 *
 * @param json_str JSON string to parse
 * @return json_object* Parsed object (caller must free with json_object_put) or NULL on error
 */
json_object *json_parse_string(const char *json_str);

/**
 * @brief Get string value from JSON object
 *
 * @param obj JSON object
 * @param key Key to lookup
 * @param default_val Default value if key not found or not a string
 * @return const char* String value or default_val
 */
const char *json_get_string(json_object *obj, const char *key, const char *default_val);

/**
 * @brief Get integer value from JSON object
 *
 * @param obj JSON object
 * @param key Key to lookup
 * @param default_val Default value if key not found or not an integer
 * @return int Integer value or default_val
 */
int json_get_int(json_object *obj, const char *key, int default_val);

/**
 * @brief Get int64 value from JSON object
 *
 * @param obj JSON object
 * @param key Key to lookup
 * @param default_val Default value if key not found or not an integer
 * @return int64_t Integer value or default_val
 */
int64_t json_get_int64(json_object *obj, const char *key, int64_t default_val);

/**
 * @brief Get boolean value from JSON object
 *
 * @param obj JSON object
 * @param key Key to lookup
 * @param default_val Default value if key not found or not a boolean
 * @return bool Boolean value or default_val
 */
bool json_get_bool(json_object *obj, const char *key, bool default_val);

/**
 * @brief Get nested object from JSON object
 *
 * @param obj JSON object
 * @param key Key to lookup
 * @return json_object* Nested object or NULL if not found
 */
json_object *json_get_object(json_object *obj, const char *key);

/**
 * @brief Get array from JSON object
 *
 * @param obj JSON object
 * @param key Key to lookup
 * @return json_object* Array object or NULL if not found or not an array
 */
json_object *json_get_array(json_object *obj, const char *key);

/**
 * @brief Check if object has a key
 *
 * @param obj JSON object
 * @param key Key to check
 * @return bool True if key exists, false otherwise
 */
bool json_has_key(json_object *obj, const char *key);

/**
 * @brief Get array length
 *
 * @param array JSON array object
 * @return size_t Array length or 0 if not an array
 */
size_t json_array_length(json_object *array);

/**
 * @brief Get element from array by index
 *
 * @param array JSON array object
 * @param index Index to retrieve
 * @return json_object* Element at index or NULL if out of bounds
 */
json_object *json_array_get(json_object *array, size_t index);

#endif /* JSON_PARSER_H */
