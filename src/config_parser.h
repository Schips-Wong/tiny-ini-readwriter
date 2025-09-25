
#ifndef CONFIG_PARSER_H
#define CONFIG_PARSER_H

#include <stdbool.h>

#define MAX_KEY_LEN   128
#define MAX_VALUE_LEN 512
#define MAX_CONFIG_ITEMS 100
#define MAX_LINE_LEN  1024
#define MAX_SECTION_LEN 128

typedef enum {
    CONFIG_STRING,
    CONFIG_INT,
    CONFIG_FLOAT,
    CONFIG_BOOL
} ConfigValueType;

typedef struct {
    char key[MAX_KEY_LEN];
    ConfigValueType type;
    union {
        char string_val[MAX_VALUE_LEN];
        int int_val;
        float float_val;
        bool bool_val;
    } value;
} ConfigItem;

typedef enum {
    LINE_TYPE_COMMENT,
    LINE_TYPE_CONFIG,
    LINE_TYPE_EMPTY,
    LINE_TYPE_SECTION
} LineType;

typedef struct {
    LineType type;
    char section[MAX_SECTION_LEN]; // 存储当前行所属的section
    union {
        ConfigItem config;
        char comment[MAX_LINE_LEN];
        char section_name[MAX_SECTION_LEN]; // 仅用于LINE_TYPE_SECTION类型
    } content;
} ConfigLine;

int load_config(const char* filename);
int save_config(const char* filename);

const char* get_config_string(const char* key);
int get_config_int(const char* key);
float get_config_float(const char* key);
bool get_config_bool(const char* key);

int set_config_string(const char* key, const char* value);
int set_config_int(const char* key, int value);
int set_config_float(const char* key, float value);
int set_config_bool(const char* key, bool value);

// 带section的配置操作函数声明
extern const char* get_config_string_with_section(const char* section, const char* key);
extern int get_config_int_with_section(const char* section, const char* key);
extern float get_config_float_with_section(const char* section, const char* key);
extern bool get_config_bool_with_section(const char* section, const char* key);
extern int set_config_string_with_section(const char* section, const char* key, const char* value);
extern int set_config_int_with_section(const char* section, const char* key, int value);
extern int set_config_float_with_section(const char* section, const char* key, float value);
extern int set_config_bool_with_section(const char* section, const char* key, bool value);

// 注释相关函数声明
extern int set_config_comment(const char* key, const char* comment);
extern int remove_config_comment(const char* key);
extern int set_config_comment_with_section(const char* section, const char* key, const char* comment);
extern int remove_config_comment_with_section(const char* section, const char* key);

void print_all_configs();

#endif

