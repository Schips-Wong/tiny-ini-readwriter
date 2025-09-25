
#include "config_parser.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>
#include <stdbool.h>

static ConfigLine config_lines[MAX_CONFIG_ITEMS];
static int line_count = 0;

static void trim_whitespace(char* str) {
    char* end;
    while(isspace((unsigned char)*str)) str++;
    if(*str == 0) return;
    end = str + strlen(str) - 1;
    while(end > str && isspace((unsigned char)*end)) end--;
    *(end+1) = 0;
}

static bool parse_bool(const char* str) {
    return (strcasecmp(str, "true") == 0 || strcasecmp(str, "yes") == 0 || strcmp(str, "1") == 0);
}

int load_config(const char* filename) {
    FILE* file = fopen(filename, "r");
    if (!file) return -1;

    char line[MAX_LINE_LEN];
    line_count = 0;
    char current_section[MAX_SECTION_LEN] = "";
    
    while (fgets(line, sizeof(line), file) && line_count < MAX_CONFIG_ITEMS) {
        // 复制整行，包括换行符
        char original_line[MAX_LINE_LEN];
        strncpy(original_line, line, MAX_LINE_LEN-1);
        original_line[MAX_LINE_LEN-1] = '\0';
        
        char* p = line;
        while (isspace((unsigned char)*p)) p++;
        
        // 处理注释行
        if (*p == '#') {
            config_lines[line_count].type = LINE_TYPE_COMMENT;
            strncpy(config_lines[line_count].section, current_section, MAX_SECTION_LEN-1);
            strncpy(config_lines[line_count].content.comment, original_line, MAX_LINE_LEN-1);
            line_count++;
            continue;
        }

        // 检查是否是空行
        if (*p == '\0' || strlen(line) <= 1) {
            config_lines[line_count].type = LINE_TYPE_EMPTY;
            strncpy(config_lines[line_count].section, current_section, MAX_SECTION_LEN-1);
            strncpy(config_lines[line_count].content.comment, original_line, MAX_LINE_LEN-1);
            line_count++;
            continue;
        }

        // 检查是否是section行
        if (*p == '[' && strchr(p, ']') != NULL) {
            // section行，格式为 [section_name]
            char* section_start = p + 1;
            char* section_end = strchr(p, ']');
            if (section_end > section_start) {
                *section_end = '\0';
                trim_whitespace(section_start);
                
                // 存储section行
                config_lines[line_count].type = LINE_TYPE_SECTION;
                strncpy(config_lines[line_count].content.section_name, section_start, MAX_SECTION_LEN-1);
                strncpy(config_lines[line_count].section, "", MAX_SECTION_LEN-1); // section行不属于任何section
                
                // 更新当前section
                strncpy(current_section, section_start, MAX_SECTION_LEN-1);
                line_count++;
                continue;
            }
            // 如果section格式不正确，作为注释处理
            config_lines[line_count].type = LINE_TYPE_COMMENT;
            strncpy(config_lines[line_count].section, current_section, MAX_SECTION_LEN-1);
            strncpy(config_lines[line_count].content.comment, original_line, MAX_LINE_LEN-1);
        } else {
            // 配置行
            char* equal = strchr(p, '=');
            if (!equal) {
                // 不是有效的配置行，作为注释处理
                config_lines[line_count].type = LINE_TYPE_COMMENT;
                strncpy(config_lines[line_count].section, current_section, MAX_SECTION_LEN-1);
                strncpy(config_lines[line_count].content.comment, original_line, MAX_LINE_LEN-1);
                line_count++;
                continue;
            }
            
            *equal = '\0';
            char* key = p;
            char* value = equal + 1;
            
            trim_whitespace(key);
            trim_whitespace(value);
            
            if (strlen(key) == 0 || strlen(value) == 0) {
                // 键或值为空，作为注释处理
                config_lines[line_count].type = LINE_TYPE_COMMENT;
                strncpy(config_lines[line_count].section, current_section, MAX_SECTION_LEN-1);
                strncpy(config_lines[line_count].content.comment, original_line, MAX_LINE_LEN-1);
                line_count++;
                continue;
            }
            
            config_lines[line_count].type = LINE_TYPE_CONFIG;
            strncpy(config_lines[line_count].section, current_section, MAX_SECTION_LEN-1);
            strncpy(config_lines[line_count].content.config.key, key, MAX_KEY_LEN-1);
            
            // 自动检测值类型
            bool is_float = false;
            char* dot = strchr(value, '.');
            
            // 更严格的浮点数检测：确保点前有数字，点后也有数字，并且整个字符串只包含数字和点
            if (dot && (dot != value) && isdigit(*(dot+1))) {
                is_float = true;
                // 检查点前后是否都是数字，并且整个字符串只包含数字、正负号和一个点
                for (const char* p = value; *p; p++) {
                    if (!isdigit(*p) && *p != '.' && *p != '+' && *p != '-') {
                        is_float = false;
                        break;
                    }
                    // 检查是否有多个点
                    if (p != dot && *p == '.') {
                        is_float = false;
                        break;
                    }
                }
            }
            
            if (is_float) {
                // 浮点数
                config_lines[line_count].content.config.type = CONFIG_FLOAT;
                config_lines[line_count].content.config.value.float_val = atof(value);
            } else if (strcasecmp(value, "true") == 0 || strcasecmp(value, "false") == 0 ||
                      strcasecmp(value, "yes") == 0 || strcasecmp(value, "no") == 0) {
                // 布尔值
                config_lines[line_count].content.config.type = CONFIG_BOOL;
                config_lines[line_count].content.config.value.bool_val = parse_bool(value);
            } else if (isdigit(*value) || (*value == '-' && isdigit(*(value+1)))) {
                // 检查整个字符串是否都是数字
                bool is_int = true;
                for (const char* p = value; *p; p++) {
                    if (!isdigit(*p) && !(*p == '-' && p == value)) {
                        is_int = false;
                        break;
                    }
                }
                if (is_int) {
                    // 整数
                    config_lines[line_count].content.config.type = CONFIG_INT;
                    config_lines[line_count].content.config.value.int_val = atoi(value);
                } else {
                    // 包含数字但不是纯整数，作为字符串处理
                    config_lines[line_count].content.config.type = CONFIG_STRING;
                    strncpy(config_lines[line_count].content.config.value.string_val, value, MAX_VALUE_LEN-1);
                }
            } else {
                // 字符串
                config_lines[line_count].content.config.type = CONFIG_STRING;
                strncpy(config_lines[line_count].content.config.value.string_val, value, MAX_VALUE_LEN-1);
            }
            
            line_count++;
        }
    }

    fclose(file);
    return 0;
}

int save_config(const char* filename) {
    FILE* file = fopen(filename, "w");
    if (!file) return -1;

    for (int i = 0; i < line_count; i++) {
        switch(config_lines[i].type) {
            case LINE_TYPE_COMMENT:
            case LINE_TYPE_EMPTY:
                fprintf(file, "%s", config_lines[i].content.comment);
                // 确保每一行都有换行符
                if (strlen(config_lines[i].content.comment) > 0 && 
                    config_lines[i].content.comment[strlen(config_lines[i].content.comment)-1] != '\n') {
                    fprintf(file, "\n");
                }
                break;
            case LINE_TYPE_SECTION:
                fprintf(file, "[%s]\n", config_lines[i].content.section_name);
                break;
            case LINE_TYPE_CONFIG:
                switch(config_lines[i].content.config.type) {
                    case CONFIG_STRING:
                        fprintf(file, "%s=%s\n", 
                                config_lines[i].content.config.key, 
                                config_lines[i].content.config.value.string_val);
                        break;
                    case CONFIG_INT:
                        fprintf(file, "%s=%d\n", 
                                config_lines[i].content.config.key, 
                                config_lines[i].content.config.value.int_val);
                        break;
                    case CONFIG_FLOAT:
                        fprintf(file, "%s=%.6f\n", 
                                config_lines[i].content.config.key, 
                                config_lines[i].content.config.value.float_val);
                        break;
                    case CONFIG_BOOL:
                        fprintf(file, "%s=%s\n", 
                                config_lines[i].content.config.key, 
                                config_lines[i].content.config.value.bool_val ? "true" : "false");
                        break;
                }
                break;
        }
    }

    fclose(file);
    return 0;
}

const char* get_config_string(const char* key) {
    for (int i = 0; i < line_count; i++) {
        if (config_lines[i].type == LINE_TYPE_CONFIG && 
            strcmp(config_lines[i].section, "") == 0 &&
            strcmp(config_lines[i].content.config.key, key) == 0) {
            if (config_lines[i].content.config.type != CONFIG_STRING) return NULL;
            return config_lines[i].content.config.value.string_val;
        }
    }
    return NULL;
}

int get_config_int(const char* key) {
    for (int i = 0; i < line_count; i++) {
        if (config_lines[i].type == LINE_TYPE_CONFIG && 
            strcmp(config_lines[i].section, "") == 0 &&
            strcmp(config_lines[i].content.config.key, key) == 0) {
            if (config_lines[i].content.config.type != CONFIG_INT) return 0;
            return config_lines[i].content.config.value.int_val;
        }
    }
    return 0;
}

float get_config_float(const char* key) {
    for (int i = 0; i < line_count; i++) {
        if (config_lines[i].type == LINE_TYPE_CONFIG && 
            strcmp(config_lines[i].section, "") == 0 &&
            strcmp(config_lines[i].content.config.key, key) == 0) {
            if (config_lines[i].content.config.type != CONFIG_FLOAT) return 0.0f;
            return config_lines[i].content.config.value.float_val;
        }
    }
    return 0.0f;
}

bool get_config_bool(const char* key) {
    for (int i = 0; i < line_count; i++) {
        if (config_lines[i].type == LINE_TYPE_CONFIG && 
            strcmp(config_lines[i].section, "") == 0 &&
            strcmp(config_lines[i].content.config.key, key) == 0) {
            if (config_lines[i].content.config.type != CONFIG_BOOL) return false;
            return config_lines[i].content.config.value.bool_val;
        }
    }
    return false;
}

int set_config_string(const char* key, const char* value) {
    // 检查是否已存在该配置项
    for (int i = 0; i < line_count; i++) {
        if (config_lines[i].type == LINE_TYPE_CONFIG && 
            strcmp(config_lines[i].section, "") == 0 &&
            strcmp(config_lines[i].content.config.key, key) == 0) {
            // 只更新值，保留配置项的位置以保持注释与配置项的关联
            config_lines[i].content.config.type = CONFIG_STRING;
            strncpy(config_lines[i].content.config.value.string_val, value, MAX_VALUE_LEN-1);
            return 0;
        }
    }

    if (line_count < MAX_CONFIG_ITEMS) {
        config_lines[line_count].type = LINE_TYPE_CONFIG;
        strncpy(config_lines[line_count].section, "", MAX_SECTION_LEN-1);
        strncpy(config_lines[line_count].content.config.key, key, MAX_KEY_LEN-1);
        config_lines[line_count].content.config.type = CONFIG_STRING;
        strncpy(config_lines[line_count].content.config.value.string_val, value, MAX_VALUE_LEN-1);
        line_count++;
        return 0;
    }

    return -1;
}

int set_config_int(const char* key, int value) {
    // 检查是否已存在该配置项
    for (int i = 0; i < line_count; i++) {
        if (config_lines[i].type == LINE_TYPE_CONFIG && 
            strcmp(config_lines[i].section, "") == 0 &&
            strcmp(config_lines[i].content.config.key, key) == 0) {
            // 只更新值，保留配置项的位置以保持注释与配置项的关联
            config_lines[i].content.config.type = CONFIG_INT;
            config_lines[i].content.config.value.int_val = value;
            return 0;
        }
    }

    if (line_count < MAX_CONFIG_ITEMS) {
        config_lines[line_count].type = LINE_TYPE_CONFIG;
        strncpy(config_lines[line_count].section, "", MAX_SECTION_LEN-1);
        strncpy(config_lines[line_count].content.config.key, key, MAX_KEY_LEN-1);
        config_lines[line_count].content.config.type = CONFIG_INT;
        config_lines[line_count].content.config.value.int_val = value;
        line_count++;
        return 0;
    }

    return -1;
}

int set_config_float(const char* key, float value) {
    // 检查是否已存在该配置项
    for (int i = 0; i < line_count; i++) {
        if (config_lines[i].type == LINE_TYPE_CONFIG && 
            strcmp(config_lines[i].section, "") == 0 &&
            strcmp(config_lines[i].content.config.key, key) == 0) {
            // 只更新值，保留配置项的位置以保持注释与配置项的关联
            config_lines[i].content.config.type = CONFIG_FLOAT;
            config_lines[i].content.config.value.float_val = value;
            return 0;
        }
    }

    if (line_count < MAX_CONFIG_ITEMS) {
        config_lines[line_count].type = LINE_TYPE_CONFIG;
        strncpy(config_lines[line_count].section, "", MAX_SECTION_LEN-1);
        strncpy(config_lines[line_count].content.config.key, key, MAX_KEY_LEN-1);
        config_lines[line_count].content.config.type = CONFIG_FLOAT;
        config_lines[line_count].content.config.value.float_val = value;
        line_count++;
        return 0;
    }

    return -1;
}

int set_config_bool(const char* key, bool value) {
    // 检查是否已存在该配置项
    for (int i = 0; i < line_count; i++) {
        if (config_lines[i].type == LINE_TYPE_CONFIG && 
            strcmp(config_lines[i].section, "") == 0 &&
            strcmp(config_lines[i].content.config.key, key) == 0) {
            // 只更新值，保留配置项的位置以保持注释与配置项的关联
            config_lines[i].content.config.type = CONFIG_BOOL;
            config_lines[i].content.config.value.bool_val = value;
            return 0;
        }
    }

    if (line_count < MAX_CONFIG_ITEMS) {
        config_lines[line_count].type = LINE_TYPE_CONFIG;
        strncpy(config_lines[line_count].section, "", MAX_SECTION_LEN-1);
        strncpy(config_lines[line_count].content.config.key, key, MAX_KEY_LEN-1);
        config_lines[line_count].content.config.type = CONFIG_BOOL;
        config_lines[line_count].content.config.value.bool_val = value;
        line_count++;
        return 0;
    }

    return -1;
}

void print_all_configs() {
    printf("=== Config File Contents ===\n");
    for (int i = 0; i < line_count; i++) {
        switch(config_lines[i].type) {
            case LINE_TYPE_COMMENT:
            case LINE_TYPE_EMPTY:
                printf("[COMMENT] %s", config_lines[i].content.comment);
                if (strlen(config_lines[i].content.comment) > 0 && 
                    config_lines[i].content.comment[strlen(config_lines[i].content.comment)-1] != '\n') {
                    printf("\n");
                }
                break;
            case LINE_TYPE_SECTION:
                printf("[SECTION] [%s]\n", config_lines[i].content.section_name);
                break;
            case LINE_TYPE_CONFIG:
                if (strlen(config_lines[i].section) > 0) {
                    printf("[CONFIG] [%s]%s=", config_lines[i].section, config_lines[i].content.config.key);
                } else {
                    printf("[CONFIG] %s=", config_lines[i].content.config.key);
                }
                switch(config_lines[i].content.config.type) {
                    case CONFIG_STRING:
                        printf("%s (string)\n", config_lines[i].content.config.value.string_val);
                        break;
                    case CONFIG_INT:
                        printf("%d (int)\n", config_lines[i].content.config.value.int_val);
                        break;
                    case CONFIG_FLOAT:
                        printf("%f (float)\n", config_lines[i].content.config.value.float_val);
                        break;
                    case CONFIG_BOOL:
                        printf("%s (bool)\n", config_lines[i].content.config.value.bool_val ? "true" : "false");
                        break;
                }
                break;
        }
    }
    printf("=== End of Config File Contents ===\n");
}

// 带section的配置操作函数实现
const char* get_config_string_with_section(const char* section, const char* key) {
    for (int i = 0; i < line_count; i++) {
        if (config_lines[i].type == LINE_TYPE_CONFIG && 
            strcmp(config_lines[i].section, section) == 0 && 
            strcmp(config_lines[i].content.config.key, key) == 0) {
            if (config_lines[i].content.config.type != CONFIG_STRING) return NULL;
            return config_lines[i].content.config.value.string_val;
        }
    }
    return NULL;
}

int get_config_int_with_section(const char* section, const char* key) {
    for (int i = 0; i < line_count; i++) {
        if (config_lines[i].type == LINE_TYPE_CONFIG && 
            strcmp(config_lines[i].section, section) == 0 && 
            strcmp(config_lines[i].content.config.key, key) == 0) {
            if (config_lines[i].content.config.type != CONFIG_INT) return 0;
            return config_lines[i].content.config.value.int_val;
        }
    }
    return 0;
}

float get_config_float_with_section(const char* section, const char* key) {
    for (int i = 0; i < line_count; i++) {
        if (config_lines[i].type == LINE_TYPE_CONFIG && 
            strcmp(config_lines[i].section, section) == 0 && 
            strcmp(config_lines[i].content.config.key, key) == 0) {
            if (config_lines[i].content.config.type != CONFIG_FLOAT) return 0.0f;
            return config_lines[i].content.config.value.float_val;
        }
    }
    return 0.0f;
}

bool get_config_bool_with_section(const char* section, const char* key) {
    for (int i = 0; i < line_count; i++) {
        if (config_lines[i].type == LINE_TYPE_CONFIG && 
            strcmp(config_lines[i].section, section) == 0 && 
            strcmp(config_lines[i].content.config.key, key) == 0) {
            if (config_lines[i].content.config.type != CONFIG_BOOL) return false;
            return config_lines[i].content.config.value.bool_val;
        }
    }
    return false;
}

int set_config_string_with_section(const char* section, const char* key, const char* value) {
    // 首先查找是否已存在该section下的key
    for (int i = 0; i < line_count; i++) {
        if (config_lines[i].type == LINE_TYPE_CONFIG && 
            strcmp(config_lines[i].section, section) == 0 && 
            strcmp(config_lines[i].content.config.key, key) == 0) {
            // 只更新值，保留配置项的位置以保持注释与配置项的关联
            config_lines[i].content.config.type = CONFIG_STRING;
            strncpy(config_lines[i].content.config.value.string_val, value, MAX_VALUE_LEN-1);
            return 0;
        }
    }

    // 如果不存在，查找该section的位置，在其后添加新的配置项
    int insert_pos = line_count;
    for (int i = 0; i < line_count; i++) {
        if (config_lines[i].type == LINE_TYPE_SECTION && 
            strcmp(config_lines[i].content.section_name, section) == 0) {
            // 找到section后，从下一行开始查找插入位置
            for (int j = i + 1; j < line_count; j++) {
                if (config_lines[j].type == LINE_TYPE_SECTION) {
                    insert_pos = j;
                    break;
                }
            }
            break;
        }
    }

    // 如果section不存在，先添加section，再添加配置项
    if (insert_pos == line_count) {
        for (int i = 0; i < line_count; i++) {
            if (config_lines[i].type == LINE_TYPE_SECTION && 
                strcmp(config_lines[i].content.section_name, section) == 0) {
                insert_pos = i + 1;
                break;
            }
        }
        
        // 如果section仍然不存在，在末尾添加section
        if (insert_pos == line_count) {
            if (line_count >= MAX_CONFIG_ITEMS) return -1;
            
            // 如果不是文件开头，先添加一个空行
            if (line_count > 0) {
                for (int i = line_count; i > 0; i--) {
                    config_lines[i] = config_lines[i - 1];
                }
                config_lines[0].type = LINE_TYPE_EMPTY;
                strncpy(config_lines[0].section, "", MAX_SECTION_LEN-1);
                strncpy(config_lines[0].content.comment, "\n", MAX_LINE_LEN-1);
                line_count++;
                insert_pos = 1;
            }
            
            // 添加section行
            if (line_count >= MAX_CONFIG_ITEMS) return -1;
            for (int i = line_count; i > insert_pos; i--) {
                config_lines[i] = config_lines[i - 1];
            }
            config_lines[insert_pos].type = LINE_TYPE_SECTION;
            strncpy(config_lines[insert_pos].content.section_name, section, MAX_SECTION_LEN-1);
            strncpy(config_lines[insert_pos].section, "", MAX_SECTION_LEN-1);
            line_count++;
            insert_pos++;
        }
    }

    // 插入新的配置项
    if (line_count >= MAX_CONFIG_ITEMS) return -1;
    for (int i = line_count; i > insert_pos; i--) {
        config_lines[i] = config_lines[i - 1];
    }
    config_lines[insert_pos].type = LINE_TYPE_CONFIG;
    strncpy(config_lines[insert_pos].section, section, MAX_SECTION_LEN-1);
    strncpy(config_lines[insert_pos].content.config.key, key, MAX_KEY_LEN-1);
    config_lines[insert_pos].content.config.type = CONFIG_STRING;
    strncpy(config_lines[insert_pos].content.config.value.string_val, value, MAX_VALUE_LEN-1);
    line_count++;
    
    return 0;
}

int set_config_int_with_section(const char* section, const char* key, int value) {
    // 首先查找是否已存在该section下的key
    for (int i = 0; i < line_count; i++) {
        if (config_lines[i].type == LINE_TYPE_CONFIG && 
            strcmp(config_lines[i].section, section) == 0 && 
            strcmp(config_lines[i].content.config.key, key) == 0) {
            // 只更新值，保留配置项的位置以保持注释与配置项的关联
            config_lines[i].content.config.type = CONFIG_INT;
            config_lines[i].content.config.value.int_val = value;
            return 0;
        }
    }

    // 如果不存在，查找该section的位置，在其后添加新的配置项
    int insert_pos = line_count;
    for (int i = 0; i < line_count; i++) {
        if (config_lines[i].type == LINE_TYPE_SECTION && 
            strcmp(config_lines[i].content.section_name, section) == 0) {
            // 找到section后，从下一行开始查找插入位置
            for (int j = i + 1; j < line_count; j++) {
                if (config_lines[j].type == LINE_TYPE_SECTION) {
                    insert_pos = j;
                    break;
                }
            }
            break;
        }
    }

    // 如果section不存在，先添加section，再添加配置项
    if (insert_pos == line_count) {
        for (int i = 0; i < line_count; i++) {
            if (config_lines[i].type == LINE_TYPE_SECTION && 
                strcmp(config_lines[i].content.section_name, section) == 0) {
                insert_pos = i + 1;
                break;
            }
        }
        
        // 如果section仍然不存在，在末尾添加section
        if (insert_pos == line_count) {
            if (line_count >= MAX_CONFIG_ITEMS) return -1;
            
            // 如果不是文件开头，先添加一个空行
            if (line_count > 0) {
                for (int i = line_count; i > 0; i--) {
                    config_lines[i] = config_lines[i - 1];
                }
                config_lines[0].type = LINE_TYPE_EMPTY;
                strncpy(config_lines[0].section, "", MAX_SECTION_LEN-1);
                strncpy(config_lines[0].content.comment, "\n", MAX_LINE_LEN-1);
                line_count++;
                insert_pos = 1;
            }
            
            // 添加section行
            if (line_count >= MAX_CONFIG_ITEMS) return -1;
            for (int i = line_count; i > insert_pos; i--) {
                config_lines[i] = config_lines[i - 1];
            }
            config_lines[insert_pos].type = LINE_TYPE_SECTION;
            strncpy(config_lines[insert_pos].content.section_name, section, MAX_SECTION_LEN-1);
            strncpy(config_lines[insert_pos].section, "", MAX_SECTION_LEN-1);
            line_count++;
            insert_pos++;
        }
    }

    // 插入新的配置项
    if (line_count >= MAX_CONFIG_ITEMS) return -1;
    for (int i = line_count; i > insert_pos; i--) {
        config_lines[i] = config_lines[i - 1];
    }
    config_lines[insert_pos].type = LINE_TYPE_CONFIG;
    strncpy(config_lines[insert_pos].section, section, MAX_SECTION_LEN-1);
    strncpy(config_lines[insert_pos].content.config.key, key, MAX_KEY_LEN-1);
    config_lines[insert_pos].content.config.type = CONFIG_INT;
    config_lines[insert_pos].content.config.value.int_val = value;
    line_count++;
    
    return 0;
}

int set_config_float_with_section(const char* section, const char* key, float value) {
    // 首先查找是否已存在该section下的key
    for (int i = 0; i < line_count; i++) {
        if (config_lines[i].type == LINE_TYPE_CONFIG && 
            strcmp(config_lines[i].section, section) == 0 && 
            strcmp(config_lines[i].content.config.key, key) == 0) {
            // 只更新值，保留配置项的位置以保持注释与配置项的关联
            config_lines[i].content.config.type = CONFIG_FLOAT;
            config_lines[i].content.config.value.float_val = value;
            return 0;
        }
    }

    // 如果不存在，查找该section的位置，在其后添加新的配置项
    int insert_pos = line_count;
    for (int i = 0; i < line_count; i++) {
        if (config_lines[i].type == LINE_TYPE_SECTION && 
            strcmp(config_lines[i].content.section_name, section) == 0) {
            // 找到section后，从下一行开始查找插入位置
            for (int j = i + 1; j < line_count; j++) {
                if (config_lines[j].type == LINE_TYPE_SECTION) {
                    insert_pos = j;
                    break;
                }
            }
            break;
        }
    }

    // 如果section不存在，先添加section，再添加配置项
    if (insert_pos == line_count) {
        for (int i = 0; i < line_count; i++) {
            if (config_lines[i].type == LINE_TYPE_SECTION && 
                strcmp(config_lines[i].content.section_name, section) == 0) {
                insert_pos = i + 1;
                break;
            }
        }
        
        // 如果section仍然不存在，在末尾添加section
        if (insert_pos == line_count) {
            if (line_count >= MAX_CONFIG_ITEMS) return -1;
            
            // 如果不是文件开头，先添加一个空行
            if (line_count > 0) {
                for (int i = line_count; i > 0; i--) {
                    config_lines[i] = config_lines[i - 1];
                }
                config_lines[0].type = LINE_TYPE_EMPTY;
                strncpy(config_lines[0].section, "", MAX_SECTION_LEN-1);
                strncpy(config_lines[0].content.comment, "\n", MAX_LINE_LEN-1);
                line_count++;
                insert_pos = 1;
            }
            
            // 添加section行
            if (line_count >= MAX_CONFIG_ITEMS) return -1;
            for (int i = line_count; i > insert_pos; i--) {
                config_lines[i] = config_lines[i - 1];
            }
            config_lines[insert_pos].type = LINE_TYPE_SECTION;
            strncpy(config_lines[insert_pos].content.section_name, section, MAX_SECTION_LEN-1);
            strncpy(config_lines[insert_pos].section, "", MAX_SECTION_LEN-1);
            line_count++;
            insert_pos++;
        }
    }

    // 插入新的配置项
    if (line_count >= MAX_CONFIG_ITEMS) return -1;
    for (int i = line_count; i > insert_pos; i--) {
        config_lines[i] = config_lines[i - 1];
    }
    config_lines[insert_pos].type = LINE_TYPE_CONFIG;
    strncpy(config_lines[insert_pos].section, section, MAX_SECTION_LEN-1);
    strncpy(config_lines[insert_pos].content.config.key, key, MAX_KEY_LEN-1);
    config_lines[insert_pos].content.config.type = CONFIG_FLOAT;
    config_lines[insert_pos].content.config.value.float_val = value;
    line_count++;
    
    return 0;
}

int set_config_bool_with_section(const char* section, const char* key, bool value) {
    // 首先查找是否已存在该section下的key
    for (int i = 0; i < line_count; i++) {
        if (config_lines[i].type == LINE_TYPE_CONFIG && 
            strcmp(config_lines[i].section, section) == 0 && 
            strcmp(config_lines[i].content.config.key, key) == 0) {
            // 只更新值，保留配置项的位置以保持注释与配置项的关联
            config_lines[i].content.config.type = CONFIG_BOOL;
            config_lines[i].content.config.value.bool_val = value;
            return 0;
        }
    }

    // 如果不存在，查找该section的位置，在其后添加新的配置项
    int insert_pos = line_count;
    for (int i = 0; i < line_count; i++) {
        if (config_lines[i].type == LINE_TYPE_SECTION && 
            strcmp(config_lines[i].content.section_name, section) == 0) {
            // 找到section后，从下一行开始查找插入位置
            for (int j = i + 1; j < line_count; j++) {
                if (config_lines[j].type == LINE_TYPE_SECTION) {
                    insert_pos = j;
                    break;
                }
            }
            break;
        }
    }

    // 如果section不存在，先添加section，再添加配置项
    if (insert_pos == line_count) {
        for (int i = 0; i < line_count; i++) {
            if (config_lines[i].type == LINE_TYPE_SECTION && 
                strcmp(config_lines[i].content.section_name, section) == 0) {
                insert_pos = i + 1;
                break;
            }
        }
        
        // 如果section仍然不存在，在末尾添加section
        if (insert_pos == line_count) {
            if (line_count >= MAX_CONFIG_ITEMS) return -1;
            
            // 如果不是文件开头，先添加一个空行
            if (line_count > 0) {
                for (int i = line_count; i > 0; i--) {
                    config_lines[i] = config_lines[i - 1];
                }
                config_lines[0].type = LINE_TYPE_EMPTY;
                strncpy(config_lines[0].section, "", MAX_SECTION_LEN-1);
                strncpy(config_lines[0].content.comment, "\n", MAX_LINE_LEN-1);
                line_count++;
                insert_pos = 1;
            }
            
            // 添加section行
            if (line_count >= MAX_CONFIG_ITEMS) return -1;
            for (int i = line_count; i > insert_pos; i--) {
                config_lines[i] = config_lines[i - 1];
            }
            config_lines[insert_pos].type = LINE_TYPE_SECTION;
            strncpy(config_lines[insert_pos].content.section_name, section, MAX_SECTION_LEN-1);
            strncpy(config_lines[insert_pos].section, "", MAX_SECTION_LEN-1);
            line_count++;
            insert_pos++;
        }
    }

    // 插入新的配置项
    if (line_count >= MAX_CONFIG_ITEMS) return -1;
    for (int i = line_count; i > insert_pos; i--) {
        config_lines[i] = config_lines[i - 1];
    }
    config_lines[insert_pos].type = LINE_TYPE_CONFIG;
    strncpy(config_lines[insert_pos].section, section, MAX_SECTION_LEN-1);
    strncpy(config_lines[insert_pos].content.config.key, key, MAX_KEY_LEN-1);
    config_lines[insert_pos].content.config.type = CONFIG_BOOL;
    config_lines[insert_pos].content.config.value.bool_val = value;
    line_count++;
    
    return 0;
}

// 为指定的配置项添加注释（位于key上方）- 不带section版本
int set_config_comment(const char* key, const char* comment) {
    // 调用带section的版本，传入空字符串作为section
    return set_config_comment_with_section("", key, comment);
}

// 移除指定配置项的注释 - 不带section版本
int remove_config_comment(const char* key) {
    // 调用带section的版本，传入空字符串作为section
    return remove_config_comment_with_section("", key);
}

// 为指定的配置项添加注释（位于key上方）- 带section版本
int set_config_comment_with_section(const char* section, const char* key, const char* comment) {
    // 首先移除该配置项可能已有的注释
    remove_config_comment_with_section(section, key);
    
    // 查找配置项的位置
    int config_pos = -1;
    for (int i = 0; i < line_count; i++) {
        if (config_lines[i].type == LINE_TYPE_CONFIG && 
            strcmp(config_lines[i].section, section) == 0 && 
            strcmp(config_lines[i].content.config.key, key) == 0) {
            config_pos = i;
            break;
        }
    }
    
    // 如果找不到配置项，返回错误
    if (config_pos == -1) {
        return -1;
    }
    
    // 检查是否有足够的空间添加注释
    if (line_count >= MAX_CONFIG_ITEMS) {
        return -1;
    }
    
    // 在配置项的上方插入注释行
    for (int i = line_count; i > config_pos; i--) {
        config_lines[i] = config_lines[i - 1];
    }
    
    // 设置注释行的内容
    config_lines[config_pos].type = LINE_TYPE_COMMENT;
    strncpy(config_lines[config_pos].section, section, MAX_SECTION_LEN-1);
    
    // 确保注释行以#开头
    if (comment[0] == '#') {
        strncpy(config_lines[config_pos].content.comment, comment, MAX_LINE_LEN-1);
    } else {
        snprintf(config_lines[config_pos].content.comment, MAX_LINE_LEN, "# %s", comment);
    }
    
    // 确保注释行末尾有换行符
    size_t len = strlen(config_lines[config_pos].content.comment);
    if (len == 0 || config_lines[config_pos].content.comment[len-1] != '\n') {
        if (len < MAX_LINE_LEN - 1) {
            config_lines[config_pos].content.comment[len] = '\n';
            config_lines[config_pos].content.comment[len+1] = '\0';
        }
    }
    
    line_count++;
    return 0;
}

// 移除指定配置项的注释 - 带section版本
int remove_config_comment_with_section(const char* section, const char* key) {
    // 查找配置项的位置
    int config_pos = -1;
    for (int i = 0; i < line_count; i++) {
        if (config_lines[i].type == LINE_TYPE_CONFIG && 
            strcmp(config_lines[i].section, section) == 0 && 
            strcmp(config_lines[i].content.config.key, key) == 0) {
            config_pos = i;
            break;
        }
    }
    
    // 如果找不到配置项，返回错误
    if (config_pos == -1) {
        return -1;
    }
    
    // 检查配置项上方是否有注释行，如果有则移除
    if (config_pos > 0 && config_lines[config_pos - 1].type == LINE_TYPE_COMMENT && 
        strcmp(config_lines[config_pos - 1].section, section) == 0) {
        // 移除注释行
        for (int i = config_pos - 1; i < line_count - 1; i++) {
            config_lines[i] = config_lines[i + 1];
        }
        line_count--;
    }
    
    return 0;
}

