#!/usr/bin/env bash

source "$(dirname "$0")"/bashlib

COMMON_DIR_PATH="$(dirname "$0")"
ARG_HELP='-h'
ARG_HELP2='--help'
ARG_CLEAN='--clean'

main()
{
    local this_script_abs_dir_path
    this_script_abs_dir_path="$(dirname "$(readlink --canonicalize "$0")")"

    # Intentional: By default, build debug executable.
    local is_release=$BASHLIB_FALSE
    local is_clean=$BASHLIB_FALSE

    local arg
    for arg in "$@"
    do
        if [ "$BASHLIB_ARG_HELP" = "$arg" ] || [ "$BASHLIB_ARG_HELP2" = "$arg" ]
        then
            show_help_then_exit

        elif [ "$BASHLIB_ARG_CLEAN" = "$arg" ]
        then
            if [ $BASHLIB_FALSE = $is_clean ]
            then
                is_clean=$BASHLIB_TRUE
            else
                printf -- '\nError: Found multiple %s arguments\n' "$BASHLIB_ARG_CLEAN"
                show_help_then_exit
            fi

        elif [ "$BASHLIB_ARG_RELEASE" = "$arg" ]
        then
            if [ $BASHLIB_FALSE = $is_release ]
            then
                is_release=$BASHLIB_TRUE
            else
                printf -- '\nError: Found multiple %s arguments\n' "$BASHLIB_ARG_RELEASE"
                show_help_then_exit
            fi
        else
            printf -- '\nError: Unknown argument: [%s]\n' "$arg"
            show_help_then_exit
        fi
    done

    if [ $BASHLIB_TRUE = $is_release ]
    then
        bashlib_logf 'Release build'
    else
        bashlib_logf 'Debug build'
    fi

    bashlib_log_and_run_cmd \
        cd "$this_script_abs_dir_path"

    if [ $BASHLIB_TRUE = $is_clean ]
    then
        bashlib_log_and_run_cmd \
            rm -f *.o \
            win32_json_value_arr.* win32_wstr_arr.* win32_shortcut_key_arr.* win32_html_dom_node_arr.* \
            win32_message_box_button_arr.* win32_rect_ex_arr.* win32_hwnd_arr.*
    fi

    bashlib_gen_dyn_arr \
        "$COMMON_DIR_PATH"      \
        'struct Win32JsonValue' \
        'Win32JsonValue'        \
        'WIN32_JSON_VALUE'      \
        'win32_json_value.h'    \
        'win32_json_value_arr'  \
        'Win32JsonValueFreeDataOrAbort'

    bashlib_gen_dyn_arr \
        "$COMMON_DIR_PATH" \
        'struct Win32WStr' \
        'Win32WStr'        \
        'WIN32_WSTR'       \
        'win32_wstr.h'     \
        'win32_wstr_arr'   \
        'Win32WStrFreeDataOrAbort'

    bashlib_gen_dyn_arr \
        "$COMMON_DIR_PATH"        \
        'struct Win32ShortcutKey' \
        'Win32ShortcutKey'        \
        'WIN32_SHORTCUT_KEY'      \
        'win32_shortcut_key.h'    \
        'win32_shortcut_key_arr'  \
        'Win32DoNotFreeData'

    bashlib_gen_dyn_arr \
        "$COMMON_DIR_PATH"        \
        'struct Win32HtmlDomNode' \
        'Win32HtmlDomNode'        \
        'WIN32_HTML_DOM_NODE'     \
        'win32_html_dom_node.h'   \
        'win32_html_dom_node_arr' \
        'Win32HtmlDomNodeFreeDataOrAbort'

    bashlib_gen_dyn_arr \
        "$COMMON_DIR_PATH"             \
        'struct Win32RichTextDomNode'  \
        'Win32RichTextDomNode'         \
        'WIN32_RICH_TEXT_DOM_NODE'     \
        'win32_rich_text_dom_node.h'   \
        'win32_rich_text_dom_node_arr' \
        'Win32RichTextDomNodeFreeDataOrAbort'

    bashlib_gen_dyn_arr \
        "$COMMON_DIR_PATH"             \
        'struct Win32MessageBoxButton' \
        'Win32MessageBoxButton'        \
        'WIN32_MESSAGE_BOX_BUTTON'     \
        'win32_message_box.h'          \
        'win32_message_box_button_arr' \
        'Win32MessageBoxButtonFreeDataOrAbort'

    bashlib_gen_dyn_arr \
        "$COMMON_DIR_PATH"  \
        'struct RECTEx'     \
        'RECTEx'            \
        'WIN32_RECT_EX'     \
        'win32_rect.h'      \
        'win32_rect_ex_arr' \
        'Win32DoNotFreeData'

    bashlib_gen_dyn_arr \
        "$COMMON_DIR_PATH" \
        'HWND'             \
        'HWND'             \
        'WIN32_HWND'       \
        'win32.h'          \
        'win32_hwnd_arr'   \
        'Win32DoNotFreeData'

    bashlib_gen_dyn_arr \
        "$COMMON_DIR_PATH" \
        'struct Win32MessageBoxRichEditAction *'     \
        'Win32MessageBoxRichEditActionPtr'           \
        'WIN32_MESSAGE_BOX_RICH_EDIT_ACTION_PTR'     \
        'win32_message_box.h'                        \
        'win32_message_box_rich_edit_action_ptr_arr' \
        'Win32MessageBoxRichEditActionPtrFreeOrAbort'

    local c_filename
    for c_filename in *.c
    do
        local bname
        # Ex: "wstr.c" -> "wstr"
        bname="$(basename "$c_filename" '.c')"
        bashlib_log_and_run_gcc_cmd_if_necessary \
            "$is_release" "$bname.c" "$bname.o"
    done

    bashlib_log_and_run_cmd \
        cd -
}

show_help_then_exit()
{
    printf -- '\n'
    printf -- 'Usage: %s [%s] [%s] [%s|%s]\n' "$0" "$BASHLIB_ARG_CLEAN" "$BASHLIB_ARG_RELEASE" "$BASHLIB_ARG_HELP" "$BASHLIB_ARG_HELP2"
    printf -- 'Build common libraries\n'
    printf -- '\n'
    printf -- 'Required Arguments:\n'
    printf -- '    None\n'
    printf -- '\n'
    printf -- 'Optional Arguments:\n'
    printf -- '    %s: Remove object files to force full rebuild\n' "$BASHLIB_ARG_CLEAN"
    printf -- '\n'
    printf -- '    %s: Strip final executable\n' "$BASHLIB_ARG_RELEASE"
    printf -- '\n'
    printf -- '    %s or %s: Show this help\n' "$BASHLIB_ARG_HELP" "$BASHLIB_ARG_HELP2"
    printf -- '\n'
    printf -- 'Compatibility Notes:\n'
    printf -- '    This Bash shell script is compatible with Linux, Cygwin, and MSYS2\n'
    printf -- '\n'

    exit 1
}

main "$@"

