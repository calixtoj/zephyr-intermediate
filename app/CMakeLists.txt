cmake_minimum_required(VERSION 3.20.0)

find_package(Zephyr REQUIRED)
project(my_zephyr_app)

target_sources_ifdef(CONFIG_LAB_1 app PRIVATE src/main.c)
target_sources_ifdef(CONFIG_LAB_2 app PRIVATE src/lab2.c)
target_sources_ifdef(CONFIG_LAB_3 app PRIVATE src/lab3.c)
target_sources_ifdef(CONFIG_LAB_4 app PRIVATE src/lab4.c)
target_sources_ifdef(CONFIG_LAB_5 app PRIVATE src/lab5.c)
