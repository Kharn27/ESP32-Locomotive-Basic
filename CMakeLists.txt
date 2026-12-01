cmake_minimum_required(VERSION 3.13)
project(loco_cyd_basic_core C)

set(CMAKE_C_STANDARD 99)
set(CMAKE_C_STANDARD_REQUIRED ON)
set(CMAKE_C_EXTENSIONS OFF)

option(BP_SANITIZERS "Enable address/undefined sanitizers on GCC/Clang" OFF)
if(CMAKE_C_COMPILER_ID MATCHES "GNU|Clang")
    add_compile_options(-Wall -Wextra -Wpedantic -Wconversion -Werror)
    if(BP_SANITIZERS)
        add_compile_options(-fsanitize=address,undefined -fno-omit-frame-pointer)
        add_link_options(-fsanitize=address,undefined)
    endif()
endif()

add_library(basic_program STATIC core/basic_program.c)
target_include_directories(basic_program PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/core)

add_library(basic_listing STATIC core/basic_listing.c)
target_include_directories(basic_listing PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/core)
target_link_libraries(basic_listing PUBLIC basic_program basic_variable_ref)

add_library(basic_tokenizer STATIC core/basic_tokenizer.c)
target_include_directories(basic_tokenizer PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/core)
target_link_libraries(basic_tokenizer PUBLIC basic_variable_ref)

add_library(basic_executor STATIC core/basic_executor.c)
target_include_directories(basic_executor PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/core)
target_link_libraries(basic_executor PUBLIC basic_program basic_variable_binding)

add_library(basic_session_runtime STATIC core/basic_session_runtime.c)
target_include_directories(basic_session_runtime PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/core)
target_link_libraries(basic_session_runtime PUBLIC basic_session basic_executor)

# HW4-RUN-BREAK-A: real BSR C99 cooperative driver, no CONSOLE integration.
add_library(hw4_run_scheduler STATIC integration/hw4_run_scheduler.c)
target_include_directories(hw4_run_scheduler PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/integration)
target_link_libraries(hw4_run_scheduler PUBLIC basic_session_runtime)
# HW4-RUN-BREAK-B: portable bounded !BREAK host UART framing.
add_library(hw4_run_break_input STATIC integration/hw4_run_break_input.c)
target_include_directories(hw4_run_break_input PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/integration)


add_library(basic_session STATIC core/basic_session.c)
target_include_directories(basic_session PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/core)
target_link_libraries(basic_session PUBLIC basic_tokenizer basic_listing basic_program)

# CLK-04-B0: standalone, pure C99 tick sample -> candidate REAL5.
add_library(basic_time STATIC core/basic_time.c)
target_include_directories(basic_time PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/core)

include(CTest)
if(BUILD_TESTING)
    add_executable(test_basic_time tests/test_basic_time.c)
    target_link_libraries(test_basic_time PRIVATE basic_time)
    add_test(NAME clk_04_b0_time_real5_ram COMMAND test_basic_time)
    add_test(NAME clk_04_b0_time_oracle_falsification COMMAND test_basic_time --falsify)
    set_tests_properties(clk_04_b0_time_oracle_falsification PROPERTIES WILL_FAIL TRUE)
endif()
# The scheduler test MUST follow include(CTest), which defines BUILD_TESTING.
if(BUILD_TESTING)
    add_executable(test_hw4_run_scheduler tests/test_hw4_run_scheduler.c)
    target_link_libraries(test_hw4_run_scheduler PRIVATE hw4_run_scheduler)
    add_test(NAME hw4_run_break_a_cooperative_bsr COMMAND test_hw4_run_scheduler)
    # J1.21-B2b: real core preview + scheduler + MODE1 VRAM bridge;
    # existing C99 GCC/Clang sanitizer and CI-ARCH gates discover this CTest.
    add_executable(test_j1_21_b2b_cls_cyd tests/test_j1_21_b2b_cls_cyd.c)
    target_link_libraries(test_j1_21_b2b_cls_cyd PRIVATE
        hw4_run_scheduler hw4_pen_bridge)
    add_test(NAME j1_21_b2b_cls_transactional_mode1
             COMMAND test_j1_21_b2b_cls_cyd)
    add_executable(test_hw4_run_break_b tests/test_hw4_run_break_b.c)
    target_link_libraries(test_hw4_run_break_b PRIVATE
        hw4_run_break_input hw4_run_scheduler hw4_pen_bridge
        cpc_diag_policy cpc_ready_policy)
    target_sources(test_hw4_run_break_b PRIVATE
        integration/hw4_cpc_escape_contract.c)
    add_test(NAME hw4_run_break_b_uart_console_contract
        COMMAND test_hw4_run_break_b
          "${CMAKE_CURRENT_SOURCE_DIR}/firmware/esp32_display_probe/main/hw4_c2_console.c")
endif()
# Labels are scheduled after the complete CMakeLists has registered all tests.
if(BUILD_TESTING)
    include(cmake/CTestLabels.cmake)
endif()
if(BUILD_TESTING)
    # J1.25-B1: 12 original/repeat CPC RAM and LIST sources, lexical only.
    # C1: RED/GREEN main-compatible WHILE when DATA-family is not reached.
    add_executable(test_j1_25_b2_c1_while_guard
        tests/test_j1_25_b2_c1_while_guard.c)
    target_link_libraries(test_j1_25_b2_c1_while_guard PRIVATE
        basic_executor basic_program basic_tokenizer)
    add_test(NAME j1_25_b2_c1_skipped_data_while_no_regression
             COMMAND test_j1_25_b2_c1_while_guard)

    # J1.25-B2: closed INTEGER RUN witness, original/repeat CPC captures.
    add_executable(test_j1_25_b2_integer_run tests/test_j1_25_b2_integer_run.c)
    target_link_libraries(test_j1_25_b2_integer_run PRIVATE
        basic_session_runtime basic_tokenizer basic_program)
    add_test(NAME j1_25_b2_integer_run_cpc
             COMMAND test_j1_25_b2_integer_run "${CMAKE_CURRENT_SOURCE_DIR}")

    # J1.25-B3: bounded scalar STRING and mixed READ, genuine CPC original/repeat.
    add_executable(test_j1_25_b3_string_run tests/test_j1_25_b3_string_run.c)
    target_link_libraries(test_j1_25_b3_string_run PRIVATE
        basic_session_runtime basic_tokenizer basic_program basic_variable_store)
    add_test(NAME j1_25_b3_string_mixed_cpc
             COMMAND test_j1_25_b3_string_run "${CMAKE_CURRENT_SOURCE_DIR}")

    add_executable(test_j1_25_b1_token_list tests/test_j1_25_b1_token_list.c)
    target_link_libraries(test_j1_25_b1_token_list PRIVATE
        basic_tokenizer basic_listing basic_program basic_executor)
    add_test(NAME j1_25_b1_data_read_restore_token_list
             COMMAND test_j1_25_b1_token_list "${CMAKE_CURRENT_SOURCE_DIR}")

    add_executable(test_basic_program tests/test_basic_program.c)
    target_link_libraries(test_basic_program PRIVATE basic_program)
    add_test(NAME basic_program COMMAND test_basic_program)

    add_executable(test_basic_tokenizer tests/test_basic_tokenizer.c)
    target_link_libraries(test_basic_tokenizer PRIVATE basic_tokenizer basic_program)
    add_test(NAME basic_tokenizer COMMAND test_basic_tokenizer)

    add_executable(test_basic_listing tests/test_basic_listing.c)
    target_link_libraries(test_basic_listing PRIVATE basic_listing basic_tokenizer)
    add_test(NAME basic_listing COMMAND test_basic_listing)

    # J1.22-B: CPC-backed 24 INTEGER logical expressions and atomic failures.
    add_executable(test_j1_22_b_integer_logical tests/test_j1_22_b_integer_logical.c)
    target_link_libraries(test_j1_22_b_integer_logical PRIVATE
        basic_executor basic_tokenizer basic_listing basic_variable_store)
    add_test(NAME j1_22_b_integer_logical_native
        COMMAND test_j1_22_b_integer_logical)

    add_executable(test_basic_executor tests/test_basic_executor.c)
    target_link_libraries(test_basic_executor PRIVATE basic_executor basic_tokenizer)
    add_test(NAME basic_executor COMMAND test_basic_executor)

    add_executable(test_basic_pen_events tests/test_basic_pen_events.c)
    target_link_libraries(test_basic_pen_events PRIVATE basic_session_runtime)
    add_test(NAME basic_pen_events COMMAND test_basic_pen_events
             "${CMAKE_CURRENT_SOURCE_DIR}")
    # J1.19-B2: typed logical PAPER events and sealed 8-case runtime matrix.
    add_executable(test_j1_19_b2_paper_native
                   tests/test_j1_19_b2_paper_native.c)
    target_link_libraries(test_j1_19_b2_paper_native PRIVATE
                          basic_session_runtime basic_variable_store)
    add_test(NAME j1_19_b2_paper_native COMMAND test_j1_19_b2_paper_native)
    # J1.18-B: 13 CPC A2 records, eight native logical palette events.
    add_executable(test_basic_ink_events tests/test_basic_ink_events.c)
    target_link_libraries(test_basic_ink_events PRIVATE basic_session_runtime)
    add_test(NAME basic_ink_events COMMAND test_basic_ink_events)

    add_executable(test_basic_session_runtime tests/test_basic_session_runtime.c)
    target_link_libraries(test_basic_session_runtime PRIVATE basic_session_runtime)
    add_test(NAME basic_session_runtime COMMAND test_basic_session_runtime)

    add_executable(test_basic_session tests/test_basic_session.c)
    target_link_libraries(test_basic_session PRIVATE basic_session)
    add_test(NAME basic_session COMMAND test_basic_session)
endif()

# J0.9 Linux host adapter. The core libraries remain platform-independent.
add_executable(loco_basic_cli host/loco_basic_cli.c)
target_link_libraries(loco_basic_cli PRIVATE basic_session_runtime)

if(BUILD_TESTING)
    # One seventh CTest suite, with ten real-process interaction scenarios.
    add_test(NAME host_cli COMMAND ${CMAKE_COMMAND}
        "-DCLI=$<TARGET_FILE:loco_basic_cli>"
        "-DTEST_TEMP_DIR=${CMAKE_CURRENT_BINARY_DIR}"
        -P "${CMAKE_CURRENT_SOURCE_DIR}/tests/test_loco_basic_cli.cmake")
endif()

# J0.11: program termination integrated through tokenizer, listing and executor.
if(BUILD_TESTING)
    add_executable(test_basic_termination tests/test_basic_termination.c)
    target_link_libraries(test_basic_termination PRIVATE basic_session_runtime)
    add_test(NAME termination COMMAND test_basic_termination)
endif()

# J0.10: end-to-end numbered comments on the existing native stack.
if(BUILD_TESTING)
    add_executable(test_basic_comments tests/test_basic_comments.c)
    target_link_libraries(test_basic_comments PRIVATE basic_session_runtime)
    add_test(NAME comments COMMAND test_basic_comments)
endif()

# J0.13: isolated, reusable decoder of CPC scalar variable references.
add_library(basic_variable_ref STATIC core/basic_variable_ref.c)
target_include_directories(basic_variable_ref PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/core)

if(BUILD_TESTING)
    add_executable(test_basic_variable_ref tests/test_basic_variable_ref.c)
    target_link_libraries(test_basic_variable_ref PRIVATE basic_variable_ref)
    add_test(NAME basic_variable_ref COMMAND test_basic_variable_ref)
endif()

# J0.14: independent implicit type table and typed canonical variable names.
add_library(basic_variable_types STATIC core/basic_variable_types.c)
target_include_directories(basic_variable_types PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/core)
target_link_libraries(basic_variable_types PUBLIC basic_variable_ref)

if(BUILD_TESTING)
    add_executable(test_basic_variable_types tests/test_basic_variable_types.c)
    target_link_libraries(test_basic_variable_types PRIVATE basic_variable_types)
    add_test(NAME basic_variable_types COMMAND test_basic_variable_types)
endif()

# J0.15: bounded scalar store, separate from the BASIC runtime.
add_library(basic_variable_store STATIC core/basic_variable_store.c)
target_include_directories(basic_variable_store PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/core)
target_link_libraries(basic_variable_store PUBLIC basic_variable_types)

if(BUILD_TESTING)
    add_executable(test_basic_variable_store tests/test_basic_variable_store.c)
    target_link_libraries(test_basic_variable_store PRIVATE basic_variable_store)
    add_test(NAME basic_variable_store COMMAND test_basic_variable_store)
endif()


# J1.23-C1: native logical LOCATE/BORDER events, isolated CORE regression
# reading J1.23-A immutable program and RUN/printer witnesses.
if(BUILD_TESTING)
    add_executable(test_j1_23_c1_locate_border_native
                   tests/test_j1_23_c1_locate_border_native.c)
    target_link_libraries(test_j1_23_c1_locate_border_native PRIVATE
                          basic_session_runtime basic_variable_store)
    add_test(NAME j1_23_c1_locate_border_native
             COMMAND test_j1_23_c1_locate_border_native
             "${CMAKE_CURRENT_SOURCE_DIR}")
endif()

# J1.24-B2: native bounded INTEGER WHILE/WEND (B1 CTest still enabled).
if(BUILD_TESTING)
    add_executable(test_j1_24_b2_while_wend_native
                   tests/test_j1_24_b2_while_wend_native.c)
    target_link_libraries(test_j1_24_b2_while_wend_native PRIVATE
                          basic_session_runtime basic_variable_store)
    add_test(NAME j1_24_b2_while_wend_native_cpc_semantic
             COMMAND test_j1_24_b2_while_wend_native
             "${CMAKE_CURRENT_SOURCE_DIR}")
endif()

# J1.24-B1: WHILE D6 / WEND D5 lexical-only CPC RAM + PRE-RUN LIST.
# 20 original/repeat authentic ROM-backed cases; no loop execution.
if(BUILD_TESTING)
    add_executable(test_j1_24_b1_while_wend_token_list
                   tests/test_j1_24_b1_while_wend_token_list.c)
    target_link_libraries(test_j1_24_b1_while_wend_token_list PRIVATE
                          basic_session_runtime basic_variable_store)
    add_test(NAME j1_24_b1_while_wend_cpc_lexical
             COMMAND test_j1_24_b1_while_wend_token_list
             "${CMAKE_CURRENT_SOURCE_DIR}")
endif()

# J1.23-B: only 82 BORDER and A9 LOCATE tokenization/LIST.
# CPC J1.23-A original/repeat immutable RAM and LIST printer fixtures.
# RUN is deliberately not enabled for either command.
if(BUILD_TESTING)
    add_executable(test_j1_23_b_locate_border_token_list
                   tests/test_j1_23_b_locate_border_token_list.c)
    target_link_libraries(test_j1_23_b_locate_border_token_list PRIVATE
                          basic_session_runtime)
    add_test(NAME j1_23_b_locate_border_cpc_lexical
             COMMAND test_j1_23_b_locate_border_token_list
             "${CMAKE_CURRENT_SOURCE_DIR}")
endif()

# J1.21-B1: CLS 8A lexical-only, exact sealed CPC RAM/LIST read-only.
if(BUILD_TESTING)
    add_executable(test_basic_cls_token_list tests/test_basic_cls_token_list.c)
    target_link_libraries(test_basic_cls_token_list PRIVATE basic_session_runtime)
    add_test(NAME basic_cls_token_list COMMAND test_basic_cls_token_list
             "${CMAKE_CURRENT_SOURCE_DIR}")
endif()

# J1.21-B2a: core-only CLS typed event and side-effect-free BSR preview.
if(BUILD_TESTING)
    # C1: direct CLS 8A typed-event preparation; core-only real BSR test.
    add_executable(test_j1_21_c1_direct_cls tests/test_j1_21_c1_direct_cls.c)
    target_link_libraries(test_j1_21_c1_direct_cls PRIVATE
        basic_session_runtime basic_variable_store basic_tokenizer)
    add_test(NAME j1_21_c1_direct_cls_atomic_cpc_d_full
             COMMAND test_j1_21_c1_direct_cls ${CMAKE_CURRENT_SOURCE_DIR})

    add_executable(test_j1_21_b2a_cls_preview tests/test_j1_21_b2a_cls_preview.c)
    target_link_libraries(test_j1_21_b2a_cls_preview PRIVATE
        basic_session_runtime basic_variable_store)
    add_test(NAME j1_21_b2a_cls_preview_commit_equivalence
             COMMAND test_j1_21_b2a_cls_preview)
endif()

# J1.20-B1: ABS token FF00, 16 CPC original/repeat RAM images and semantic LIST.
# No ABS runtime executable is registered or linked beyond the legacy engine.
if(BUILD_TESTING)
    add_executable(test_basic_abs_token_list tests/test_basic_abs_token_list.c)
    target_link_libraries(test_basic_abs_token_list PRIVATE basic_session_runtime)
    add_test(NAME basic_abs_token_list COMMAND test_basic_abs_token_list
             "${CMAKE_CURRENT_SOURCE_DIR}")
endif()

# J0.16: thirteenth suite, explicit scalar references in PRINT/LIST only.
if(BUILD_TESTING)
    add_executable(test_basic_explicit_variable_tokens tests/test_basic_explicit_variable_tokens.c)
    target_link_libraries(test_basic_explicit_variable_tokens PRIVATE
                          basic_variable_ref basic_session_runtime)
    add_test(NAME explicit_variable_tokens COMMAND test_basic_explicit_variable_tokens)
endif()


# J0.17: native, side-effect-free explicit scalar reference to store binding.
add_library(basic_variable_binding STATIC core/basic_variable_binding.c)
target_include_directories(basic_variable_binding PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/core)
target_link_libraries(basic_variable_binding PUBLIC basic_variable_ref
                      basic_variable_types basic_variable_store)

if(BUILD_TESTING)
    add_executable(test_basic_variable_binding tests/test_basic_variable_binding.c)
    target_link_libraries(test_basic_variable_binding PRIVATE basic_variable_binding)
    add_test(NAME basic_variable_binding COMMAND test_basic_variable_binding)
endif()

# J0.18: fifteenth CTest suite, CPC INTEGER assignment token representations.
if(BUILD_TESTING)
    add_executable(test_basic_integer_assignment_tokens
                   tests/test_basic_integer_assignment_tokens.c)
    target_link_libraries(test_basic_integer_assignment_tokens PRIVATE
                          basic_variable_store basic_session_runtime)
    add_test(NAME integer_assignment_tokens COMMAND test_basic_integer_assignment_tokens)
endif()

# J0.19: sixteenth suite, execution of standalone INTEGER assignments.
if(BUILD_TESTING)
    add_executable(test_basic_integer_assignment_runtime
                   tests/test_basic_integer_assignment_runtime.c)
    target_link_libraries(test_basic_integer_assignment_runtime PRIVATE
                          basic_session_runtime basic_variable_binding)
    add_test(NAME integer_assignment_runtime COMMAND test_basic_integer_assignment_runtime)
endif()

# J0.20: seventeenth suite, read-only PRINT of explicit CPC INTEGER scalars.
if(BUILD_TESTING)
    add_executable(test_basic_integer_variable_print
                   tests/test_basic_integer_variable_print.c)
    target_link_libraries(test_basic_integer_variable_print PRIVATE
                          basic_session_runtime basic_variable_binding)
    add_test(NAME integer_variable_print COMMAND test_basic_integer_variable_print)
endif()

# J0.21: eighteenth CTest suite, token-only INTEGER source-reference addition.
if(BUILD_TESTING)
    add_executable(test_basic_integer_expression_tokens
                   tests/test_basic_integer_expression_tokens.c)
    target_link_libraries(test_basic_integer_expression_tokens PRIVATE
                          basic_session_runtime basic_variable_binding)
    add_test(NAME integer_expression_tokens COMMAND test_basic_integer_expression_tokens)
endif()

# J0.22: nineteenth CTest suite, bounded native INTEGER addition.
if(BUILD_TESTING)
    add_executable(test_basic_integer_expression_runtime
                   tests/test_basic_integer_expression_runtime.c)
    target_link_libraries(test_basic_integer_expression_runtime PRIVATE
                          basic_session_runtime basic_variable_binding)
    add_test(NAME integer_expression_runtime COMMAND test_basic_integer_expression_runtime)
endif()

# J0.23: architecture-native ABI inventory; no ESP32 HAL or core mutation.
add_executable(basic_memory_budget tools/basic_memory_budget.c)
target_include_directories(basic_memory_budget PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/core)
if(BUILD_TESTING)
    add_test(NAME memory_budget COMMAND basic_memory_budget)
endif()

# J0.24: independent historical fixtures when present; no emulator or ROM in CI.
add_executable(basic_program_image_cli tools/basic_program_image_cli.c)
target_link_libraries(basic_program_image_cli PRIVATE basic_session)
if(BUILD_TESTING)
    find_package(Python3 COMPONENTS Interpreter REQUIRED)
    add_test(NAME cpc_differential_infrastructure COMMAND
        ${Python3_EXECUTABLE} "${CMAKE_CURRENT_SOURCE_DIR}/tools/cpc_diff.py"
        --manifest "${CMAKE_CURRENT_SOURCE_DIR}/tests/fixtures/cpc6128/manifest.json"
        --cli "$<TARGET_FILE:loco_basic_cli>"
        --image-cli "$<TARGET_FILE:basic_program_image_cli>" --ci)
endif()

# J0.24-C2: permanently versioned CPC evidence; no Caprice32/ROM needed.
# The previous 21 suites remain unchanged; this is an additional integrity gate.
if(BUILD_TESTING)
    add_test(NAME cpc_persistent_evidence COMMAND
        ${Python3_EXECUTABLE} "${CMAKE_CURRENT_SOURCE_DIR}/tools/cpc_evidence.py"
        --self-test)
endif()

# J0.24-C3: verify genuine CPC program-only fixtures and SHA provenance.
# All 22 previous portable C99 test suites remain unchanged.
if(BUILD_TESTING)
    add_test(NAME cpc_token_permanent_evidence COMMAND
        ${Python3_EXECUTABLE} "${CMAKE_CURRENT_SOURCE_DIR}/tools/cpc_token_evidence.py"
        --permanent --self-test)
endif()

# J0.24-C6: twenty-fourth CTest suite, immutable CPC RUN/printer oracle.
# The C99 core and twenty-three preceding suites are unchanged.
if(BUILD_TESTING)
    add_test(NAME cpc_run_behavior_permanent_evidence COMMAND
        ${Python3_EXECUTABLE} "${CMAKE_CURRENT_SOURCE_DIR}/tests/oracles/cpc_run_evidence.py"
        --evidence "${CMAKE_CURRENT_SOURCE_DIR}/tests/fixtures/cpc6128/run_behavior"
        --permanent --self-test)
endif()

# J0.24-C7: twenty-fifth portable CTest suite, immutable CPC LIST printer
# evidence and coordinated-tamper negative probes. No emulator needed locally.
if(BUILD_TESTING)
    add_test(NAME cpc_list_printer_permanent_evidence COMMAND
        ${Python3_EXECUTABLE} "${CMAKE_CURRENT_SOURCE_DIR}/tests/oracles/cpc_list_evidence.py"
        --evidence "${CMAKE_CURRENT_SOURCE_DIR}/tests/fixtures/cpc6128/list_printer"
        --permanent --self-test)
endif()

# J0.24-C8: twenty-sixth portable CTest suite. Genuine CPC screen PNGs
# are visual evidence only; this test verifies SHA/provenance, not text bytes.
# The 25 previous CTest suites are preserved unchanged.
if(BUILD_TESTING)
    add_test(NAME cpc_list_screen_permanent_evidence COMMAND
        ${Python3_EXECUTABLE} "${CMAKE_CURRENT_SOURCE_DIR}/tests/oracles/cpc_screen_evidence.py"
        --evidence "${CMAKE_CURRENT_SOURCE_DIR}/tests/fixtures/cpc6128/list_screen"
        --permanent --self-test)
endif()

# J0.26: exit evidence audit is NOT an automatic phase transition.
# Check real archived bytes, approved validators and deliberate negative mutations.
if(BUILD_TESTING)
    add_test(NAME j0_exit_evidence_audit COMMAND
        ${Python3_EXECUTABLE} "${CMAKE_CURRENT_SOURCE_DIR}/tools/j0_exit_audit.py"
        --self-test)
endif()


# J0.27-A: the oracle evidence is permanent, independently approved, and
# required. CTest fails closed if a source/PNG/printer byte/manifest is absent.
if(BUILD_TESTING)
    find_package(Python3 COMPONENTS Interpreter REQUIRED)
    add_test(NAME numeric_print_provenance
        COMMAND "${Python3_EXECUTABLE}"
            "${CMAKE_CURRENT_SOURCE_DIR}/tests/oracles/numeric_print_evidence.py"
            --evidence "${CMAKE_CURRENT_SOURCE_DIR}/tests/fixtures/cpc6128/numeric_print"
            --permanent --self-test)
endif()

# J0.27-B2: approved historical six-case printer bytes sealed in Git.
# Portable on Linux with/without sanitizers; no ROM/emulator required.
if(BUILD_TESTING)
    add_test(NAME cpc_signed_print_permanent_evidence COMMAND
        ${Python3_EXECUTABLE}
        "${CMAKE_CURRENT_SOURCE_DIR}/tests/oracles/signed_print_evidence.py"
        --evidence "${CMAKE_CURRENT_SOURCE_DIR}/tests/fixtures/cpc6128/signed_print"
        --permanent --self-test)
endif()

# J0.28: live CLI token/LIST/RUN and post-C1 INTEGER presentation audit.
# Does not change historical classifications or authorize J0/J1 transition.
if(BUILD_TESTING)
    add_test(NAME j0_post_c1_gate_audit COMMAND
        ${Python3_EXECUTABLE} "${CMAKE_CURRENT_SOURCE_DIR}/tools/j0_post_c1_audit.py"
        --cli "$<TARGET_FILE:loco_basic_cli>"
        --image-cli "$<TARGET_FILE:basic_program_image_cli>" --self-test)
endif()

# J1.1: historical CPC RAM oracle for signed INTEGER assignments, independent
# of the host tokenizer; each binary fixture is pinned by explicit SHA-256.
if(BUILD_TESTING)
    add_test(NAME j1_signed_assignment_differential COMMAND
        ${Python3_EXECUTABLE} "${CMAKE_CURRENT_SOURCE_DIR}/tools/j1_signed_assignment_audit.py"
        --cli "$<TARGET_FILE:loco_basic_cli>"
        --image-cli "$<TARGET_FILE:basic_program_image_cli>" --self-test)
endif()

# J1.2-B: separate current/native capability and regression suite.
# Historical J1.2-A sealed proof and its original statuses remain untouched.
if(BUILD_TESTING)
    add_executable(test_basic_integer16 tests/test_basic_integer16.c)
    target_link_libraries(test_basic_integer16 PRIVATE basic_session_runtime
                          basic_variable_binding)
    add_test(NAME integer16_literals COMMAND test_basic_integer16)
    add_test(NAME j1_2_b_native_cpc_differential
        COMMAND ${Python3_EXECUTABLE} "${CMAKE_CURRENT_SOURCE_DIR}/tools/j1_2_b_native_verify.py"
        --cli "$<TARGET_FILE:loco_basic_cli>"
        --image-cli "$<TARGET_FILE:basic_program_image_cli>" --self-test)
    add_test(NAME j1_2_a_historical_boundary_seal
        COMMAND ${Python3_EXECUTABLE} "${CMAKE_CURRENT_SOURCE_DIR}/tools/j1_2_boundary_verify.py"
        --permanent --self-test)
endif()

# J1.2-C: NMIN REAL5 INTEGER boundary; archive remains immutable.
if(BUILD_TESTING)
    add_executable(test_basic_integer_min tests/test_basic_integer_min.c)
    target_link_libraries(test_basic_integer_min PRIVATE basic_session_runtime
                          basic_variable_binding)
    add_test(NAME integer_min_real5 COMMAND test_basic_integer_min)
    add_test(NAME j1_2_c_nmin_cpc_differential
        COMMAND ${Python3_EXECUTABLE} "${CMAKE_CURRENT_SOURCE_DIR}/tools/j1_2_c_native_verify.py"
        --cli "$<TARGET_FILE:loco_basic_cli>"
        --image-cli "$<TARGET_FILE:basic_program_image_cli>" --self-test)
endif()

# J1.3-B: live native INTEGER subtraction; CPC J1.3-A archives are READ ONLY.
if(BUILD_TESTING)
    add_executable(test_basic_integer_subtraction
                   tests/test_basic_integer_subtraction.c)
    target_link_libraries(test_basic_integer_subtraction PRIVATE
                          basic_session_runtime basic_variable_binding)
    add_test(NAME integer_subtraction_f5 COMMAND test_basic_integer_subtraction)
    add_test(NAME j1_3_b_native_cpc_differential
        COMMAND ${Python3_EXECUTABLE}
        "${CMAKE_CURRENT_SOURCE_DIR}/tools/j1_3_b_native_verify.py"
        --cli "$<TARGET_FILE:loco_basic_cli>"
        --image-cli "$<TARGET_FILE:basic_program_image_cli>" --self-test)
endif()

# J1.4-B: bounded native F6 multiplication; historical J1.4-A stays immutable.
if(BUILD_TESTING)
    add_executable(test_basic_integer_multiplication
                   tests/test_basic_integer_multiplication.c)
    target_link_libraries(test_basic_integer_multiplication PRIVATE
                          basic_session_runtime basic_variable_binding)
    add_test(NAME integer_multiplication_f6 COMMAND test_basic_integer_multiplication)
    add_test(NAME j1_4_b_native_cpc_differential COMMAND
        ${Python3_EXECUTABLE}
        "${CMAKE_CURRENT_SOURCE_DIR}/tools/j1_4_b_native_verify.py"
        --cli "$<TARGET_FILE:loco_basic_cli>"
        --image-cli "$<TARGET_FILE:basic_program_image_cli>" --self-test)
endif()

# J1.5-B: native F9 INTEGER division, immutable J1.5-A ROM acquisition.
# Existing 40 suites remain unchanged; archive and historical classification read-only.
if(BUILD_TESTING)
    add_executable(test_basic_integer_division
                   tests/test_basic_integer_division.c)
    target_link_libraries(test_basic_integer_division PRIVATE
                          basic_session_runtime basic_variable_binding)
    add_test(NAME integer_division_f9 COMMAND test_basic_integer_division)
    add_test(NAME j1_5_b_native_cpc_differential COMMAND
        ${Python3_EXECUTABLE}
        "${CMAKE_CURRENT_SOURCE_DIR}/tools/j1_5_b_native_verify.py"
        --cli "$<TARGET_FILE:loco_basic_cli>"
        --image-cli "$<TARGET_FILE:basic_program_image_cli>" --self-test)
endif()

# HW4-A: isolated portable CPC video contract, independent of BASIC.
add_library(cpc_video STATIC video/cpc_video.c video/cpc_palette.c)
target_include_directories(cpc_video PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/video)
add_executable(test_cpc_video tests/test_cpc_video.c)
target_link_libraries(test_cpc_video PRIVATE cpc_video)
add_executable(cpc_video_ppm tools/cpc_video_ppm.c)
target_link_libraries(cpc_video_ppm PRIVATE cpc_video)
if(BUILD_TESTING)
    add_test(NAME cpc_video COMMAND test_cpc_video)
    add_test(NAME cpc_video_ppm_determinism COMMAND
        ${Python3_EXECUTABLE}
        "${CMAKE_CURRENT_SOURCE_DIR}/tests/test_cpc_video_ppm.py"
        "$<TARGET_FILE:cpc_video_ppm>"
        "${CMAKE_CURRENT_BINARY_DIR}/hw4_preview_verified")
endif()

# HW4-DISP-RENDER-A: independent frozen generic reference and exact RGB565
# comparison, including negative/multimode cases. Host benchmark is a separate
# executable so ordinary C99/sanitizer CTest does not measure instrumentation.
if(BUILD_TESTING)
    add_executable(test_hw4_render_a
        tests/test_hw4_render_a.c tests/hw4_render_a_reference.c)
    target_link_libraries(test_hw4_render_a PRIVATE cpc_video)
    target_include_directories(test_hw4_render_a PRIVATE
        ${CMAKE_CURRENT_SOURCE_DIR}/tests)
    add_test(NAME hw4_disp_render_a_rgb565_exact
             COMMAND test_hw4_render_a)

    add_executable(bench_hw4_render_a
        tests/bench_hw4_render_a.c tests/hw4_render_a_reference.c)
    target_link_libraries(bench_hw4_render_a PRIVATE cpc_video)
    target_include_directories(bench_hw4_render_a PRIVATE
        ${CMAKE_CURRENT_SOURCE_DIR}/tests)
endif()

# J1.6-B: CPC FB MOD INTEGER, immutable J1.6-A original evidence only.
# Two new portable suites, preserving all 42 previous regressions unchanged.
if(BUILD_TESTING)
    add_executable(test_basic_integer_mod tests/test_basic_integer_mod.c)
    target_link_libraries(test_basic_integer_mod PRIVATE
                          basic_session_runtime basic_variable_binding)
    add_test(NAME integer_mod_fb COMMAND test_basic_integer_mod)
    add_test(NAME j1_6_b_native_cpc_differential COMMAND
        ${Python3_EXECUTABLE}
        "${CMAKE_CURRENT_SOURCE_DIR}/tools/j1_6_b_native_verify.py"
        --cli "$<TARGET_FILE:loco_basic_cli>"
        --image-cli "$<TARGET_FILE:basic_program_image_cli>" --self-test)
endif()


# HW4-DISP-PROFILE-A: independent C99 frame accounting, including negative cases.
add_library(hw4_disp_profile STATIC video/hw4_disp_profile.c)
target_include_directories(hw4_disp_profile PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/video)
if(BUILD_TESTING)
    add_executable(test_hw4_disp_profile tests/test_hw4_disp_profile.c)
    target_link_libraries(test_hw4_disp_profile PRIVATE hw4_disp_profile)
    add_test(NAME hw4_disp_profile_accounting COMMAND test_hw4_disp_profile)
    add_executable(bench_hw4_disp_profile tests/bench_hw4_disp_profile.c)
    target_link_libraries(bench_hw4_disp_profile PRIVATE hw4_disp_profile)
    add_test(NAME hw4_disp_profile_host_overhead COMMAND bench_hw4_disp_profile)
endif()

# HW4-SCROLL-OPT-A0: portable bounded telemetry, no LCD or BASIC dependency.
add_library(hw4_scroll_metrics STATIC video/hw4_scroll_metrics.c)
target_include_directories(hw4_scroll_metrics PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/video)
if(BUILD_TESTING)
    add_executable(test_hw4_scroll_metrics tests/test_hw4_scroll_metrics.c)
    target_link_libraries(test_hw4_scroll_metrics PRIVATE hw4_scroll_metrics)
    add_test(NAME hw4_scroll_a0_classification COMMAND test_hw4_scroll_metrics)
    add_test(NAME hw4_scroll_a0_uart_parser COMMAND ${Python3_EXECUTABLE}
        "${CMAKE_CURRENT_SOURCE_DIR}/tests/test_hw4_scroll_metrics_parser.py")
endif()

# HW4-C1: native BASIC output bytes -> portable MODE 1 text adapter -> VRAM.
# Independent Linux verification, no ROM, TFT transport, heap or fixture edits.
add_library(cpc_text STATIC video/cpc_text.c)
target_include_directories(cpc_text PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/video)
target_link_libraries(cpc_text PUBLIC cpc_video)
if(BUILD_TESTING)
    add_executable(test_cpc_text tests/test_cpc_text.c)
    target_link_libraries(test_cpc_text PRIVATE cpc_text)
    add_test(NAME hw4_c1_text_boundaries COMMAND test_cpc_text)

    add_executable(test_hw4_c1_integration tests/test_hw4_c1_integration.c)
    target_link_libraries(test_hw4_c1_integration PRIVATE
                          cpc_text basic_session_runtime)
    add_test(NAME hw4_c1_native_runtime_tft_bytes COMMAND test_hw4_c1_integration)
endif()

add_library(hw4_pen_bridge STATIC integration/hw4_pen_bridge.c)
target_include_directories(hw4_pen_bridge PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/integration)
target_link_libraries(hw4_pen_bridge PUBLIC basic_session_runtime cpc_text cpc_uart_console)
if(BUILD_TESTING)
    add_executable(test_hw4_pen_a tests/test_hw4_pen_a.c)
    target_link_libraries(test_hw4_pen_a PRIVATE hw4_pen_bridge
                          cpc_diag_policy cpc_ready_policy)
    add_test(NAME hw4_pen_a_typed_events_mode1 COMMAND test_hw4_pen_a)
    # HW4-PEN-LOGICAL-B1: separate C/D oracle and atomicity regression gate.
    add_test(NAME hw4_pen_logical_b1_cpc_cd_mode1 COMMAND test_hw4_pen_a --b1)
    # RED/GREEN: feed the actual production CONSOLE source to the test.
    set_tests_properties(hw4_pen_a_typed_events_mode1 PROPERTIES
        ENVIRONMENT "HW4_PEN_C2_CONSOLE_SOURCE=${CMAKE_CURRENT_SOURCE_DIR}/firmware/esp32_display_probe/main/hw4_c2_console.c")
    # C3: source-level boot gate for production CONSOLE with negative mutants.
    # The gate exercises the actual app_main/prompt/repaint_dirty return
    # contracts, without claiming on-device LCD/boot execution.
    add_test(NAME hw4_pen_c3_console_boot_contract COMMAND
        ${Python3_EXECUTABLE}
        "${CMAKE_CURRENT_SOURCE_DIR}/tools/hw4_pen_c3_boot_contract.py"
        "${CMAKE_CURRENT_SOURCE_DIR}/firmware/esp32_display_probe/main/hw4_c2_console.c"
        --self-test)
endif()

# J1.7-B: F4 explicit INTEGER+INTEGER. Original J1.7-A captures are READ ONLY.
# Two portable suites added to 48 main suites, including HW4-C1.
if(BUILD_TESTING)
    add_executable(test_basic_integer_add_vars tests/test_basic_integer_add_vars.c)
    target_link_libraries(test_basic_integer_add_vars PRIVATE
                          basic_session_runtime basic_variable_binding)
    add_test(NAME integer_add_vars_f4 COMMAND test_basic_integer_add_vars)
    add_test(NAME j1_7_b_native_cpc_differential COMMAND
        ${Python3_EXECUTABLE}
        "${CMAKE_CURRENT_SOURCE_DIR}/tools/j1_7_b_native_verify.py"
        --cli "$<TARGET_FILE:loco_basic_cli>"
        --image-cli "$<TARGET_FILE:basic_program_image_cli>" --self-test)
endif()

# J1.8-B: F5 subtraction between two explicit INTEGER references, two gates.
if(BUILD_TESTING)
    add_executable(test_basic_integer_sub_vars tests/test_basic_integer_sub_vars.c)
    target_link_libraries(test_basic_integer_sub_vars PRIVATE
                          basic_session_runtime basic_variable_binding)
    add_test(NAME integer_sub_vars_f5 COMMAND test_basic_integer_sub_vars)
    add_test(NAME j1_8_b_native_cpc_differential COMMAND
        ${Python3_EXECUTABLE}
        "${CMAKE_CURRENT_SOURCE_DIR}/tools/j1_8_b_native_verify.py"
        --cli "$<TARGET_FILE:loco_basic_cli>"
        --image-cli "$<TARGET_FILE:basic_program_image_cli>" --self-test)
endif()

# HW4-SHOT-A: portable bounded encoder and two host gates (C99 + real
# PNG reconstruction using the already-approved P0 Python decoder).
add_library(hw4_shot_uart STATIC io/hw4_shot_uart.c)
target_include_directories(hw4_shot_uart PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/io)
if(BUILD_TESTING)
    add_executable(test_hw4_shot_uart tests/test_hw4_shot_uart.c)
    target_link_libraries(test_hw4_shot_uart PRIVATE hw4_shot_uart cpc_video uart_line)
    add_test(NAME hw4_shot_a_uart_emitter COMMAND test_hw4_shot_uart)
    add_test(NAME hw4_shot_a_png_roundtrip COMMAND
        ${Python3_EXECUTABLE}
        "${CMAKE_CURRENT_SOURCE_DIR}/tests/test_hw4_shot_uart_png.py"
        "$<TARGET_FILE:test_hw4_shot_uart>"
        "${CMAKE_CURRENT_SOURCE_DIR}/tools/hw4_shot_decode.py")
endif()

# HW4-C2: independent portable UART collection and screen echo/paging.
add_library(uart_line STATIC io/uart_line.c)
target_include_directories(uart_line PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/io)
add_library(cpc_diag_policy STATIC io/cpc_diag_policy.c)
target_include_directories(cpc_diag_policy PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/io)
target_link_libraries(cpc_diag_policy PUBLIC basic_session_runtime cpc_text)
add_library(cpc_ready_policy STATIC io/cpc_ready_policy.c)
target_include_directories(cpc_ready_policy PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/io)
target_link_libraries(cpc_ready_policy PUBLIC cpc_text)
add_library(cpc_uart_console STATIC io/cpc_uart_console.c)
target_include_directories(cpc_uart_console PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/io)
target_link_libraries(cpc_uart_console PUBLIC cpc_text)
if(BUILD_TESTING)
    add_executable(test_uart_line tests/test_uart_line.c)
    target_link_libraries(test_uart_line PRIVATE uart_line)
    add_test(NAME hw4_c2_uart_line_boundaries COMMAND test_uart_line)

    add_executable(test_cpc_uart_console tests/test_cpc_uart_console.c)
    target_link_libraries(test_cpc_uart_console PRIVATE cpc_uart_console uart_line)
    add_test(NAME hw4_c2_screen_paging COMMAND test_cpc_uart_console)

    # J1-DIAG-RETRO-A1a: screen-oracled GOSUB/RETURN, negative GOTO/IF/PEN.
    add_executable(test_j1_diag_retro_a1a tests/test_j1_diag_retro_a1a.c)
    target_link_libraries(test_j1_diag_retro_a1a PRIVATE
                          cpc_diag_policy cpc_ready_policy basic_session_runtime)
    add_test(NAME j1_diag_retro_a1a_gosub_return
             COMMAND test_j1_diag_retro_a1a)
    # J1.24-B3: actual BSR failures through central CPC diagnostic/Ready
    # policies, plus fake-origin and buffer-atomicity negative controls.
    add_executable(test_j1_24_b3_while_wend_diagnostics
                   tests/test_j1_24_b3_while_wend_diagnostics.c)
    target_link_libraries(test_j1_24_b3_while_wend_diagnostics PRIVATE
                          cpc_diag_policy cpc_ready_policy
                          basic_session_runtime)
    target_include_directories(test_j1_24_b3_while_wend_diagnostics
                               PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/integration)
    add_test(NAME j1_24_b3_while_wend_cpc_diagnostics
             COMMAND test_j1_24_b3_while_wend_diagnostics)

    # J1.24-B4: immutable CPC positive witnesses -> real BSR -> MODE1 text
    # -> central Ready policy. Entirely host-only, no CORE/firmware change.
    add_executable(test_j1_24_b4_while_wend_cyd_e2e
                   tests/test_j1_24_b4_while_wend_cyd_e2e.c)
    target_link_libraries(test_j1_24_b4_while_wend_cyd_e2e PRIVATE
                          cpc_diag_policy cpc_ready_policy
                          basic_session_runtime)
    add_test(NAME j1_24_b4_while_wend_cyd_e2e
             COMMAND test_j1_24_b4_while_wend_cyd_e2e
                     "${CMAKE_CURRENT_SOURCE_DIR}")

    add_executable(test_hw4_diag_a tests/test_hw4_diag_a.c)
    target_link_libraries(test_hw4_diag_a PRIVATE
                          cpc_diag_policy cpc_ready_policy cpc_uart_console
                          cpc_boot uart_line basic_session_runtime)
    add_test(NAME hw4_diag_a_native_cpc_diagnostic COMMAND test_hw4_diag_a)
    add_test(NAME hw4_diag_a_independent_cpc_permanent
             COMMAND ${Python3_EXECUTABLE}
             "${CMAKE_CURRENT_SOURCE_DIR}/tools/hw4_diag_a_evidence.py")
    add_executable(test_hw4_ready_a tests/test_hw4_ready_a.c)
    target_link_libraries(test_hw4_ready_a PRIVATE
                          cpc_ready_policy cpc_uart_console cpc_boot uart_line
                          basic_session_runtime)
    add_test(NAME hw4_ready_a_real_policy_vram_runtime COMMAND test_hw4_ready_a)

    add_executable(test_hw4_c2_integration tests/test_hw4_c2_integration.c)
    target_link_libraries(test_hw4_c2_integration PRIVATE
                          uart_line cpc_uart_console basic_session_runtime)
    add_test(NAME hw4_c2_native_uart_runtime_tft COMMAND test_hw4_c2_integration)
endif()


# J1.9-B: grouped F6/F9/FB, two CTest gates, immutable original archives.
if(BUILD_TESTING)
    add_executable(test_basic_integer_binary_family
                   tests/test_basic_integer_binary_family.c)
    target_link_libraries(test_basic_integer_binary_family PRIVATE
                          basic_session_runtime basic_variable_binding)
    add_test(NAME integer_binary_family_f6_f9_fb
             COMMAND test_basic_integer_binary_family)
    add_test(NAME j1_9_b_native_cpc_differential COMMAND
        ${Python3_EXECUTABLE}
        "${CMAKE_CURRENT_SOURCE_DIR}/tools/j1_9_b_native_verify.py"
        --cli "$<TARGET_FILE:loco_basic_cli>"
        --image-cli "$<TARGET_FILE:basic_program_image_cli>" --self-test)
endif()


# J1.10-A: independent CPC6128 IF/THEN oracle only. No native flow code.
# Fail closed on any changed original RAM, printer, source, manifest, or SHA.
if(BUILD_TESTING)
    add_test(NAME j1_10_a_if_then_cpc_permanent COMMAND
        ${Python3_EXECUTABLE}
        "${CMAKE_CURRENT_SOURCE_DIR}/tools/j1_10_if_then_verify.py"
        --permanent --self-test)
endif()

# HW4-C3-A: shared HW3 boot layout -> native CPC VRAM.
add_library(cpc_boot STATIC video/cpc_boot.c)
target_include_directories(cpc_boot PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/video)
target_link_libraries(cpc_boot PUBLIC cpc_text)
if(BUILD_TESTING)
    add_executable(test_hw4_c3_boot tests/test_hw4_c3_boot.c
                   firmware/esp32_display_probe/main/cpc_font.c)
    target_include_directories(test_hw4_c3_boot PRIVATE
              ${CMAKE_CURRENT_SOURCE_DIR}/firmware/esp32_display_probe/main)
    target_link_libraries(test_hw4_c3_boot PRIVATE cpc_boot cpc_uart_console)
    add_test(NAME hw4_c3_boot_screen COMMAND test_hw4_c3_boot)
endif()

# J1.10-B: native autonomous IF INTEGER THEN line. CPC oracle stays read-only.
if(BUILD_TESTING)
    add_executable(test_basic_if_then_integer
                   tests/test_basic_if_then_integer.c)
    target_link_libraries(test_basic_if_then_integer PRIVATE
                          basic_session_runtime basic_variable_binding)
    add_test(NAME j1_10_b_if_then_integer_native
             COMMAND test_basic_if_then_integer)
    add_test(NAME j1_10_b_if_then_cpc_differential COMMAND
        ${Python3_EXECUTABLE}
        "${CMAKE_CURRENT_SOURCE_DIR}/tools/j1_10_b_native_verify.py"
        --cli "$<TARGET_FILE:loco_basic_cli>"
        --image-cli "$<TARGET_FILE:basic_program_image_cli>" --self-test)
endif()


# J1.11-A: independent CPC6128 GOSUB/RETURN oracle, strictly pre-native.
# Missing/unsealed archives fail closed until independent GHCR acquisition.
if(BUILD_TESTING)
    add_test(NAME j1_11_a_gosub_return_cpc_permanent COMMAND
        ${Python3_EXECUTABLE}
        "${CMAKE_CURRENT_SOURCE_DIR}/tools/j1_11_gosub_return_verify.py"
        --permanent --self-test)
endif()

# J1.11-B: native bounded GOSUB/RETURN, independent post-B differential.
# The 16 J1.11-A archives and pre-B UNSUPPORTED classifications stay immutable.
if(BUILD_TESTING)
    add_executable(test_basic_gosub_return tests/test_basic_gosub_return.c)
    target_link_libraries(test_basic_gosub_return PRIVATE
                          basic_session_runtime basic_listing basic_tokenizer)
    add_test(NAME j1_11_b_gosub_return_native COMMAND test_basic_gosub_return)
    add_test(NAME j1_11_b_gosub_return_cpc_differential COMMAND
        ${Python3_EXECUTABLE}
        "${CMAKE_CURRENT_SOURCE_DIR}/tools/j1_11_b_native_verify.py"
        --cli "$<TARGET_FILE:loco_basic_cli>"
        --image-cli "$<TARGET_FILE:basic_program_image_cli>" --self-test)
endif()

# HW4-C3-B2: native MODE1 scroll, bounded dirty retention under injected
# transport errors. The host retry proves transport-conditional resumption only.
if(BUILD_TESTING)
    add_executable(test_hw4_c3_b2_scroll tests/test_hw4_c3_b2_scroll.c)
    target_link_libraries(test_hw4_c3_b2_scroll PRIVATE cpc_uart_console)
    add_test(NAME hw4_c3_b2_mode1_scroll_dma_retry
             COMMAND test_hw4_c3_b2_scroll)

    # C1: same 53-byte fixture, frame-by-frame and coalesced screen comparison.
    add_executable(test_hw4_c3_b2_c1_batch tests/test_hw4_c3_b2_c1_batch.c)
    target_link_libraries(test_hw4_c3_b2_c1_batch PRIVATE cpc_uart_console)
    add_test(NAME hw4_c3_b2_c1_lcd_batch_fail_stop
             COMMAND test_hw4_c3_b2_c1_batch)
endif()

# J1.12-A: independent CPC6128 FOR/NEXT INTEGER oracle only.
# Fail closed before authentic acquisition and independent digest sealing.
if(BUILD_TESTING)
    add_test(NAME j1_12_a_for_next_cpc_permanent COMMAND
        ${Python3_EXECUTABLE}
        "${CMAKE_CURRENT_SOURCE_DIR}/tools/j1_12_for_next_verify.py"
        --permanent --self-test)
endif()

# J1.12-B1: CPC FOR/NEXT INTEGER encoding and LIST only; B2 runtime blocked.
# Compare *only* sealed FOR/NEXT control records, not PRINT #8 program RAM.
if(BUILD_TESTING)
    add_executable(test_basic_for_next_b1 tests/test_basic_for_next_b1.c)
    target_link_libraries(test_basic_for_next_b1 PRIVATE
                          basic_session_runtime basic_tokenizer basic_listing
                          basic_variable_store)
    add_test(NAME j1_12_b1_for_next_tokens_list
             COMMAND test_basic_for_next_b1)
    add_test(NAME j1_12_b1_for_next_cpc_differential COMMAND
        ${Python3_EXECUTABLE}
        "${CMAKE_CURRENT_SOURCE_DIR}/tools/j1_12_b1_native_verify.py"
        --image-cli "$<TARGET_FILE:basic_program_image_cli>"
        --cli "$<TARGET_FILE:loco_basic_cli>" --self-test)
endif()

# HW4-FONT-A: font-only HOST gate, no CPC ROM and no ESP-IDF runtime.
# Link the actual shared HW3 font, real MODE1 video/console and native BASIC
# session to test 95/95 ASCII through UART echo, source and LIST pixels.
if(BUILD_TESTING)
    add_executable(test_hw4_font_ascii
        tests/test_hw4_font_ascii.c
        firmware/esp32_display_probe/main/cpc_font.c)
    target_include_directories(test_hw4_font_ascii PRIVATE
        ${CMAKE_CURRENT_SOURCE_DIR}/firmware/esp32_display_probe/main)
    target_link_libraries(test_hw4_font_ascii PRIVATE
        cpc_uart_console uart_line basic_session_runtime basic_variable_binding)
    add_test(NAME hw4_font_a_ascii95_canonical_mode1
             COMMAND test_hw4_font_ascii)
endif()

# J1.12-B2: bounded native FOR/NEXT INTEGER execution + sealed CPC traces.
# B1's token/LIST differential remains independently active.
if(BUILD_TESTING)
    add_executable(test_basic_for_next_b2 tests/test_basic_for_next_b2.c)
    target_link_libraries(test_basic_for_next_b2 PRIVATE
                          basic_session_runtime basic_tokenizer basic_listing
                          basic_variable_store)
    add_test(NAME j1_12_b2_for_next_native
             COMMAND test_basic_for_next_b2)
    add_test(NAME j1_12_b2_for_next_cpc_differential COMMAND
        ${Python3_EXECUTABLE}
        "${CMAKE_CURRENT_SOURCE_DIR}/tools/j1_12_b2_native_verify.py"
        --cli "$<TARGET_FILE:loco_basic_cli>" --self-test)
endif()

# J1.13-A: only oracle acquisition; C99 evaluator is untouched.
if(BUILD_TESTING)
    add_test(NAME j1_13_a_relations_source_matrix COMMAND
        ${Python3_EXECUTABLE} "${CMAKE_CURRENT_SOURCE_DIR}/tools/j1_13_relational_if_verify.py" --check-sources)
    if(EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/tests/fixtures/cpc6128/j1_13_integer_relations/manifest.json")
        add_test(NAME j1_13_a_relations_cpc_permanent COMMAND
            ${Python3_EXECUTABLE} "${CMAKE_CURRENT_SOURCE_DIR}/tools/j1_13_relational_if_verify.py" --permanent --self-test)
    endif()
endif()


# J1.13-B: six native signed INTEGER relations in autonomous IF only.
# A separate post-B CPC differential reads unchanged J1.13-A archives.
if(BUILD_TESTING)
    add_executable(test_basic_integer_relational_if
                   tests/test_basic_integer_relational_if.c)
    target_link_libraries(test_basic_integer_relational_if PRIVATE
                          basic_session_runtime basic_tokenizer basic_listing
                          basic_variable_binding)
    add_test(NAME j1_13_b_integer_relational_native
             COMMAND test_basic_integer_relational_if)
    add_test(NAME j1_13_b_relational_cpc_differential COMMAND
        ${Python3_EXECUTABLE}
        "${CMAKE_CURRENT_SOURCE_DIR}/tools/j1_13_b_native_verify.py"
        --cli "$<TARGET_FILE:loco_basic_cli>"
        --image-cli "$<TARGET_FILE:basic_program_image_cli>" --self-test)
endif()

# HW4-EDIT-A: real source line -> portable movable UART editor -> MODE1
# -> native BASIC session, with no LCD/FreeRTOS dependency.
if(BUILD_TESTING)
    add_executable(test_hw4_edit_a
        tests/test_hw4_edit_a.c
        firmware/esp32_display_probe/main/cpc_font.c)
    target_include_directories(test_hw4_edit_a PRIVATE
        ${CMAKE_CURRENT_SOURCE_DIR}/firmware/esp32_display_probe/main)
    target_link_libraries(test_hw4_edit_a PRIVATE
        uart_line cpc_uart_console basic_session_runtime basic_variable_binding)
    add_test(NAME hw4_edit_a_cursor_source_vram COMMAND test_hw4_edit_a)
endif()

# J1.14-A is strictly an independent CPC oracle, never native ELSE support.
if(BUILD_TESTING)
    add_test(NAME j1_14_a_inline_source_matrix COMMAND
        ${Python3_EXECUTABLE} "${CMAKE_CURRENT_SOURCE_DIR}/tools/j1_14_if_inline_else_verify.py"
        --check-sources)
    if(EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/tests/fixtures/cpc6128/j1_14_if_inline_else/manifest.json")
        add_test(NAME j1_14_a_inline_cpc_permanent COMMAND
            ${Python3_EXECUTABLE} "${CMAKE_CURRENT_SOURCE_DIR}/tools/j1_14_if_inline_else_verify.py"
            --permanent --self-test)
    endif()
endif()
# HW4-EDIT-P1: video-owned MODE1 E2; no COPY or change to BASIC input.
if(BUILD_TESTING)
    add_executable(test_hw4_edit_p1 tests/test_hw4_edit_p1.c)
    target_link_libraries(test_hw4_edit_p1 PRIVATE
                          cpc_boot cpc_uart_console uart_line)
    add_test(NAME hw4_edit_p1_mode1_semantic_cells COMMAND test_hw4_edit_p1)
    add_test(NAME hw4_edit_p1_red_green_mutations COMMAND
        ${Python3_EXECUTABLE}
        "${CMAKE_CURRENT_SOURCE_DIR}/tools/hw4_edit_p1_mutation.py" --self-test)
endif()


# J1.14-B: native closed inline INTEGER IF/ELSE and sealed CPC post-B differential.
if(BUILD_TESTING)
    add_executable(test_basic_if_inline_else tests/test_basic_if_inline_else.c)
    target_link_libraries(test_basic_if_inline_else PRIVATE
        basic_session_runtime basic_tokenizer basic_listing basic_variable_binding)
    add_test(NAME j1_14_b_native_if_inline_else
        COMMAND test_basic_if_inline_else)
    add_test(NAME j1_14_b_cpc_record_branch_differential
        COMMAND ${Python3_EXECUTABLE}
        "${CMAKE_CURRENT_SOURCE_DIR}/tools/j1_14_b_native_verify.py"
        --cli "$<TARGET_FILE:loco_basic_cli>"
        --image-cli "$<TARGET_FILE:basic_program_image_cli>" --self-test)
endif()

# J1.15-A: independent ROM STRING oracle; never native runtime support.
if(BUILD_TESTING)
    add_test(NAME j1_15_a_string_source_matrix COMMAND
        ${Python3_EXECUTABLE} "${CMAKE_CURRENT_SOURCE_DIR}/tools/j1_15_string_scalar_verify.py" --check-sources)
    if(EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/tests/fixtures/cpc6128/j1_15_string_scalar/manifest.json")
        add_test(NAME j1_15_a_string_cpc_permanent COMMAND
            ${Python3_EXECUTABLE} "${CMAKE_CURRENT_SOURCE_DIR}/tools/j1_15_string_scalar_verify.py" --permanent --self-test)
    endif()
endif()

# J1.15-B: native bounded scalar STRING and CPC-original partial-record tests.
if(BUILD_TESTING)
    add_executable(test_j1_15_b_string_native tests/test_j1_15_b_string_native.c)
    target_link_libraries(test_j1_15_b_string_native PRIVATE
                          basic_session_runtime basic_variable_store)
    add_test(NAME j1_15_b_native_string_cpc_partial COMMAND
             test_j1_15_b_string_native
             "${CMAKE_CURRENT_SOURCE_DIR}/tests/oracles/inputs/j1_15_a"
             "${CMAKE_CURRENT_SOURCE_DIR}/tests/fixtures/cpc6128/j1_15_string_scalar")
endif()

# J1.16-B: immutable CPC R_HALF and native REAL5 half scalar.
if(BUILD_TESTING)
    add_executable(test_j1_16_b_real5_half tests/test_j1_16_b_real5_half.c)
    target_link_libraries(test_j1_16_b_real5_half PRIVATE
        basic_session_runtime basic_variable_store)
    add_test(NAME j1_16_b_native_real5_half_cpc_partial
        COMMAND test_j1_16_b_real5_half
        "${CMAKE_CURRENT_SOURCE_DIR}/tests/fixtures/cpc6128/j1_16_real5_scalar")
endif()

# HW4-EDIT-B1-A: additive host-only navigation regression.
add_library(cpc_screen_nav STATIC io/cpc_screen_nav.c)
target_include_directories(cpc_screen_nav PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/io)
target_link_libraries(cpc_screen_nav PUBLIC cpc_uart_console uart_line)
if(BUILD_TESTING)
    add_executable(test_hw4_edit_b1_a tests/test_hw4_edit_b1_a.c)
    target_link_libraries(test_hw4_edit_b1_a PRIVATE cpc_screen_nav)
    add_test(NAME hw4_edit_b1_a_screen_navigation COMMAND test_hw4_edit_b1_a)
endif()

# J1.15-C: console-owned 64x64 arena, exact production header and negative edges.
if(BUILD_TESTING)
    add_executable(test_j1_15_c_cyd_arena tests/test_j1_15_c_cyd_arena.c)
    target_include_directories(test_j1_15_c_cyd_arena PRIVATE
        ${CMAKE_CURRENT_SOURCE_DIR}/firmware/esp32_display_probe/main)
    target_link_libraries(test_j1_15_c_cyd_arena PRIVATE
        basic_session_runtime basic_variable_store)
    add_test(NAME j1_15_c_cyd_console_string_arena COMMAND test_j1_15_c_cyd_arena)
endif()

# HW4-EDIT-B1-B: U04 editor-focus vertical refusal and native BASIC C99 proof.
if(BUILD_TESTING)
    add_executable(test_hw4_edit_b1_b tests/test_hw4_edit_b1_b.c)
    target_link_libraries(test_hw4_edit_b1_b PRIVATE
        cpc_screen_nav basic_session_runtime basic_variable_binding)
    add_test(NAME hw4_edit_b1_b_vertical_guard COMMAND test_hw4_edit_b1_b)
endif()

# J1.16-A: independent CPC REAL5 scalar oracle, source-only before first genuine capture.
if(BUILD_TESTING)
    add_test(NAME j1_16_a_real5_source_matrix COMMAND
        ${Python3_EXECUTABLE} "${CMAKE_CURRENT_SOURCE_DIR}/tools/j1_16_real5_scalar_verify.py" --check-sources)
    if(EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/tests/fixtures/cpc6128/j1_16_real5_scalar/manifest.json")
        add_test(NAME j1_16_a_real5_cpc_permanent COMMAND
            ${Python3_EXECUTABLE} "${CMAKE_CURRENT_SOURCE_DIR}/tools/j1_16_real5_scalar_verify.py" --permanent --self-test)
    endif()
endif()

# J1.16-C: immutable CPC R_QUARTER and both bounded REAL5 witnesses.
if(BUILD_TESTING)
    add_executable(test_j1_16_c_real5_quarter tests/test_j1_16_c_real5_quarter.c)
    target_link_libraries(test_j1_16_c_real5_quarter PRIVATE
        basic_session_runtime basic_variable_store)
    add_test(NAME j1_16_c_native_real5_quarter_cpc_partial
        COMMAND test_j1_16_c_real5_quarter
        "${CMAKE_CURRENT_SOURCE_DIR}/tests/fixtures/cpc6128/j1_16_real5_scalar")
endif()

# J1.16-D-B: independent native REAL5 negative witness and two sealed CPC archives.
if(BUILD_TESTING)
    add_executable(test_j1_16_d_b_real5_negative
                   tests/test_j1_16_d_b_real5_negative.c)
    target_link_libraries(test_j1_16_d_b_real5_negative PRIVATE
                          basic_session_runtime basic_variable_store)
    add_test(NAME j1_16_d_b_native_signed_real5_cpc_partial
        COMMAND test_j1_16_d_b_real5_negative
        "${CMAKE_CURRENT_SOURCE_DIR}/tests/fixtures/cpc6128/j1_16_real5_scalar"
        "${CMAKE_CURRENT_SOURCE_DIR}/tests/fixtures/cpc6128/j1_16_d_a_negative_store")
endif()

# J1.16-D-A: read-only CPC6128 STOP-boundary REAL5 variable-store proof.
if(BUILD_TESTING AND EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/tests/fixtures/cpc6128/j1_16_d_a_negative_store/manifest.json")
    add_test(NAME j1_16_d_a_signed_real5_store_permanent
        COMMAND ${Python3_EXECUTABLE}
        "${CMAKE_CURRENT_SOURCE_DIR}/tools/j1_16_d_a_store.py"
        --evidence "${CMAKE_CURRENT_SOURCE_DIR}/tests/fixtures/cpc6128/j1_16_d_a_negative_store"
        --permanent --self-test)
endif()

# J1.16-E-A: source/history gate is always active. The archival pin gate
# becomes mandatory as soon as genuine Caprice32 records exist.
if(BUILD_TESTING)
    add_test(NAME j1_16_e_a_scalar_store_sources
        COMMAND ${Python3_EXECUTABLE}
        "${CMAKE_CURRENT_SOURCE_DIR}/tools/j1_16_e_a_store.py" --check-sources)
    if(EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/tests/fixtures/cpc6128/j1_16_e_a_small_store/manifest.json")
        add_test(NAME j1_16_e_a_scalar_store_permanent
            COMMAND ${Python3_EXECUTABLE}
            "${CMAKE_CURRENT_SOURCE_DIR}/tools/j1_16_e_a_store.py"
            --evidence "${CMAKE_CURRENT_SOURCE_DIR}/tests/fixtures/cpc6128/j1_16_e_a_small_store"
            --permanent --self-test)
    endif()
endif()

# J1.16-E-B: bounded implicit REAL5 0/1/-1 plus three historic witnesses.
if(BUILD_TESTING)
    add_executable(test_j1_16_e_b_real5_small tests/test_j1_16_e_b_real5_small.c)
    target_link_libraries(test_j1_16_e_b_real5_small PRIVATE
        basic_session_runtime basic_variable_store)
    add_test(NAME j1_16_e_b_native_real5_small_cpc_partial
        COMMAND test_j1_16_e_b_real5_small
        "${CMAKE_CURRENT_SOURCE_DIR}/tests/fixtures/cpc6128/j1_16_real5_scalar"
        "${CMAKE_CURRENT_SOURCE_DIR}/tests/fixtures/cpc6128/j1_16_e_a_small_store")
endif()

# HW4-TOUCH-T1: ESP-IDF-independent PENIRQ gesture state machine.
# The console compiles this SAME source; CI tests mock GPIO and time.
if(BUILD_TESTING)
    add_executable(test_hw4_touch_t1
        tests/test_hw4_touch_t1.c
        firmware/esp32_display_probe/main/hw4_touch_t1.c)
    target_include_directories(test_hw4_touch_t1 PRIVATE
        ${CMAKE_CURRENT_SOURCE_DIR}/firmware/esp32_display_probe/main)
    target_compile_options(test_hw4_touch_t1 PRIVATE -std=c99 -Wall
        -Wextra -Wpedantic -Wconversion -Werror)
    add_test(NAME hw4_touch_t1_gestures COMMAND test_hw4_touch_t1)
endif()

# HW4-ESC-BREAK-A: host C99 UART framing experiment only (no firmware linkage).
if(BUILD_TESTING)
    add_executable(test_hw4_cpc_escape_contract
        tests/test_hw4_cpc_escape_contract.c
        integration/hw4_cpc_escape_contract.c)
    target_include_directories(test_hw4_cpc_escape_contract PRIVATE
        ${CMAKE_CURRENT_SOURCE_DIR}/integration)
    add_test(NAME hw4_esc_break_a_transport_contract
             COMMAND test_hw4_cpc_escape_contract)
endif()

# CLK-02: identical HW4 phase accounting C99 unit and strict UART falsifications.
# Testing-only additions: no product target or scheduler/render linkage changes.
if(BUILD_TESTING)
    add_executable(test_clk_02_phase tests/test_clk_02_phase.c)
    target_include_directories(test_clk_02_phase PRIVATE
        ${CMAKE_CURRENT_SOURCE_DIR}/firmware/esp32_display_probe/main)
    target_compile_options(test_clk_02_phase PRIVATE
        -std=c99 -Wall -Wextra -Wpedantic -Wconversion -Werror)
    add_test(NAME clk_02_run_phase_accounting COMMAND test_clk_02_phase)
    add_test(NAME clk_02_uart_adversarial COMMAND
        ${Python3_EXECUTABLE} -m unittest discover
        -s "${CMAKE_CURRENT_SOURCE_DIR}/tests"
        -p "test_clk_02_uart.py" -v)
endif()
