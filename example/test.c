#include <stdio.h>
#include "config_parser.h"

int main() {
    // 加载配置文件
    if (load_config("config.conf") != 0) {
        printf("Failed to load config file\n");
        return 1;
    }

    // 获取浮点数值
    float timeout = get_config_float("timeout");
    printf("Timeout: %.2f seconds\n", timeout);

    // 获取其他类型值
    int port = get_config_int("server_port");
    const char* ip = get_config_string("server_ip");
    bool debug = get_config_bool("debug_mode");

    printf("Server: %s:%d\n", ip, port);
    printf("Debug mode: %s\n", debug ? "ON" : "OFF");

    // 测试添加注释功能
    printf("\n添加配置项注释...\n");
    set_config_comment("timeout", "这是超时时间设置（秒）");
    set_config_comment("server_ip", "服务器IP地址");
    set_config_comment("server_port", "服务器端口号");

    // 测试带section的配置
    printf("\n添加带section的配置项...\n");
    set_config_string_with_section("database", "host", "192.168.1.100");
    set_config_int_with_section("database", "port", 3306);
    set_config_string_with_section("database", "username", "admin");
    set_config_string_with_section("database", "password", "password123");
    set_config_bool_with_section("database", "enabled", true);
    set_config_float_with_section("database", "connection_timeout", 5.5);

    // 为带section的配置项添加注释
    set_config_comment_with_section("database", "host", "数据库服务器地址");
    set_config_comment_with_section("database", "port", "数据库服务器端口");

    // 测试修改配置值
    printf("\n修改配置项值...\n");
    set_config_float("timeout", 1.23);

    // 添加新浮点配置
    set_config_float("pi_value", 3.1415926535);
    set_config_comment("pi_value", "圆周率值");

    // 测试IP地址等带点号非小数值的处理
    printf("\n测试带点号非小数值的处理...\n");
    const char* db_host = get_config_string_with_section("database", "host");
    printf("数据库主机: %s (作为字符串正确处理)\n", db_host);

    // 测试移除注释
    printf("\n移除部分配置项注释...\n");
    remove_config_comment_with_section("net", "server_ip");

    // 保存配置到文件
    printf("\n保存配置到文件 config_updated.conf...\n");
    save_config("config_updated.conf");

    // 打印所有配置
    printf("\n所有配置项（含注释）:\n");
    print_all_configs();

    return 0;
}

