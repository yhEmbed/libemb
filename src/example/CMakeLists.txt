cmake_minimum_required(VERSION 3.5...4.0)
project(emb_examples LANGUAGES C)

set(CMAKE_C_STANDARD 11)
set(CMAKE_C_STANDARD_REQUIRED ON)

set(EMB_INCLUDE_DIRS
    ${CMAKE_SOURCE_DIR}/../inc
    ${CMAKE_SOURCE_DIR}/../inc/utils
    ${CMAKE_SOURCE_DIR}/../inc/hal
)

set(EXAMPLES_OUTPUT_DIR ${CMAKE_BINARY_DIR}/../bin/examples)
set(EXAMPLES_OUTPUT_DIR ${CMAKE_BINARY_DIR})

set(EMB_EXAMPLES
    logger_example
    uart_example
    timer_example
    gpio_example
    queue_example
    iic_example
    fifo_example
)

set(EMB_EXAMPLE_SOURCES
    logger_example:utils/logger_example.c
    uart_example:hal/uart_example.c
    timer_example:utils/timer_example.c
    gpio_example:hal/gpio_example.c
    queue_example:utils/queue_example.c
    iic_example:hal/iic_example.c
    fifo_example:hal/fifo_example.c
)
foreach(example_entry ${EMB_EXAMPLE_SOURCES})
    string(REPLACE ":" ";" entry_parts ${example_entry})
    list(GET entry_parts 0 example_name)
    list(GET entry_parts 1 source_path)
    
    if(NOT EXISTS ${CMAKE_CURRENT_SOURCE_DIR}/${source_path})
        message(WARNING "Source file not found: ${source_path} for example ${example_name}")
        continue()
    endif()
    
    add_executable(${example_name} ${source_path})
    
    target_include_directories(${example_name} PRIVATE ${EMB_INCLUDE_DIRS})
    
    # 链接emb库和gpiod库（如果找到）
    target_link_libraries(${example_name} PRIVATE emb)
    if(GPIOD_LIBRARY)
        target_link_libraries(${example_name} PRIVATE ${GPIOD_LIBRARY})
    endif()
    
    set_target_properties(${example_name} PROPERTIES
        RUNTIME_OUTPUT_DIRECTORY ${EXAMPLES_OUTPUT_DIR}
        OUTPUT_NAME ${example_name}
    )
    
    message(STATUS "Added example: ${example_name} (${source_path})")
endforeach()

get_property(all_examples DIRECTORY PROPERTY BUILDSYSTEM_TARGETS)

if(all_examples)
    install(TARGETS ${all_examples}
        RUNTIME DESTINATION bin
    )

    message(STATUS "Will install examples to: ${CMAKE_INSTALL_PREFIX}/bin")
endif()


message(STATUS "")
message(STATUS "========================================")
message(STATUS "Embedded Library Examples Configuration")
message(STATUS "========================================")
message(STATUS "Examples output directory: ${EXAMPLES_OUTPUT_DIR}")
message(STATUS "Total examples configured: ${all_examples}")
message(STATUS "========================================")