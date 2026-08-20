#!/usr/bin/env python
#encoding: utf-8
import binascii
import sys
import re
import os
import time
import os

# py name
script_filename = os.path.basename(__file__)

def read_var_level(line_str):
    ret_val_level = -1
    if len(line_str) >= 4:
        if (line_str[1] == '<') and (line_str[3] == '>'):
            ret_val_level = int(line_str[2])
    return ret_val_level

def ergodic_lines_with_string_v1(var_content_lines, search_str):
    line_cnt = 0
    ret_line_cnt = 0
    for line in var_content_lines:
        line_cnt += 1
        line_new = line.strip()
        if len(search_str) <= len(line_new):
            if search_str == line_new[0:len(search_str)]:
                ret_line_cnt = line_cnt
                break
    return ret_line_cnt

def ergodic_lines_with_string_v2(var_content_lines, var_content_lines_len, line_rcd_pos, val_name_str, val_type_str):
    spec_str0 = 'Abbrev Number:'
    spec_str1 = 'DW_AT_type'
    spec_str2 = 'DW_AT_data_member_location'
    type_str = '' # Variable type code
    off_str = '' # Offset
    status_str = '' # Status flag
    stp = 0
    val_level_stash = 0
    i = line_rcd_pos
    while i >= 0:
        if spec_str0 in var_content_lines[i]:
            val_level_stash = read_var_level(var_content_lines[i])
            break
        i -= 1
    i_stash = i
    while True:
        # Search for the target field (variable name)
        if stp == 0:
            if val_name_str in var_content_lines[i]:
                status_str = '1'
                stp = 1
        # Search for the type code and offset
        else:
            if spec_str1 in var_content_lines[i]:
                # Match <0x..> expression
                type_str = re.findall(r'<0x(.+?)>', var_content_lines[i])[0]
            elif spec_str2 in var_content_lines[i]:
                # Negative lookahead to ensure the colon is not captured before the desired number
                off_str = re.findall(r'\d+(?!.*:)', var_content_lines[i])[0]
            # End of the target description field
            if read_var_level(var_content_lines[i]) > 0:
                break
        i += 1
        if i >= var_content_lines_len:
            break
        if val_level_stash == read_var_level(var_content_lines[i]):
            break
    # Target field (variable name) not found
    if status_str == '':
        i = i_stash
        stp = 0
        while True:
            # Search for the target field (status code)
            if stp == 0:
                if val_type_str in var_content_lines[i]:
                    stp = 1
            else:
                # Update the type code
                if spec_str1 in var_content_lines[i]:
                    # Match <0x..> expression
                    type_str = re.findall(r'<0x(.+?)>', var_content_lines[i])[0]
                # End of the target description field
                if read_var_level(var_content_lines[i]) > 0:
                    break
            i += 1
            if i >= var_content_lines_len:
                break
            if val_level_stash == read_var_level(var_content_lines[i]):
                break
    return [type_str, off_str, status_str]

def write_content_to_file(file_path, fout_annotation_list, fout_macro_list, var_off_list):
    # Open the file in read and write mode
    with open(file_path, 'r+') as fout_file:
        # Read all the lines from the file
        lines = fout_file.readlines()
        insert_line_number = 0
        for line in lines:
            # If the line contains "#define"
            if "#define" in line:
                break
            insert_line_number += 1
        out_content = []
        var_off_list_len = len(var_off_list)
        if var_off_list_len != 0:
            out_content.append('\n/*****   Macro Definition of Relative Offset of Variables   *****/\n\n')
            list_idx = 0
            while list_idx < var_off_list_len:
                out_content.append(fout_annotation_list[list_idx])
                parsed_val = fout_macro_list[list_idx].ljust(62) + var_off_list[list_idx]
                out_content.append('#define ' + parsed_val.upper() + '\n')
                list_idx += 1
        lines[insert_line_number + 1:insert_line_number + 1] = out_content
        # Move the file pointer to the beginning of the file
        fout_file.seek(0)
        # Write the updated lines back to the file
        fout_file.writelines(lines)

def format_deal_v0(val_str, base_str):
    # ACCEPT_REMOTE_ENTER_SNIFF -> ARES
    val_words = val_str.split('_')
    val_formatted_str = ''.join(val_word[0] for val_word in val_words if val_word)
    base_words = base_str.split('_')
    base_formatted_str = ''.join(base_word[0] for base_word in base_words if base_word)
    if len(base_words) > 1:
        base_formatted_str = base_formatted_str + '_' + base_words[0]
    return ('OFF_'+val_formatted_str+'_IN_'+base_formatted_str).upper()

def check_and_rename(variable_name, name_list):
    name_line_idx = 0
    for name_line in name_list:
        if variable_name in name_line:
            if (variable_name + '_0') not in name_line:
                name_list[name_line_idx] = name_line.replace(variable_name, (variable_name + '_0'))
            name_line_idx = -1
            break
        name_line_idx += 1
    # Rename if the variable name is duplicated
    if name_line_idx == -1:
        i = 1
        new_name = variable_name + '_' + str(i)
        while new_name in name_list:
            i += 1
            new_name = variable_name + '_' + str(i)
        return new_name
    # Return directly if the variable name is not duplicated
    else:
        return variable_name

# chip name
out_path = "./"
fin_name = str(sys.argv[1])
fout_name = str(sys.argv[2])

def symbol_offset_parse():
    chip_id_name = ''
    match = re.search(r'symbol_(.*?)\.h', fout_name)
    if match:
        chip_id_name = match.group(1)
    else:
        err_str = script_filename + ": Second argument should be named in the format 'xxx_symbol_xxxx.h'"
        print("\033[31m" + err_str+ "\033[0m")
        return
    chip_id_name_v1 = ''
    chip_id_name_parts = chip_id_name.split('_')

    if len(chip_id_name_parts) > 1:
        if chip_id_name_parts[0].isdigit():
            chip_id_name_v1 = '_' + chip_id_name_parts[1]
        else:
            chip_id_name_v1 = '_' + chip_id_name

    # file name
    fin_file_path = out_path + fin_name
    var_file_path = out_path + 'fw_var.txt'
    fout_file_path = out_path + fout_name
    if os.path.exists(fin_file_path) == False:
        print(fin_file_path + ' not found!')
        return
    if os.path.exists(var_file_path) == False:
        print(var_file_path + ' not found!')
        return
    if os.path.exists(fout_file_path) == False:
        print(fout_file_path + ' not found!')
        return
    # Open the file in read mode
    fin_file = open(fin_file_path, 'r')
    # Open the file in read mode
    var_file = open(var_file_path, 'r')
    var_content_lines = var_file.readlines();
    var_content_lines_len = len(var_content_lines)
    var_file.close()
    symbol_size_dict = {}
    for line in fin_file:
        line = line.strip()
        if '/' in line:
            symbol_size_dict[line.split('/', 1)[0]] = 0
    for key in symbol_size_dict:
        i = 0
        while i < var_content_lines_len:
            if (key in var_content_lines[i]) and (i+1 < var_content_lines_len):
                if 'DW_AT_byte_size' in var_content_lines[i+1]:
                    symbol_size_dict[key] = i
                    break
            i += 1
    fin_file.seek(0)
    fin_line = "@@"
    fout_annotation_list = []
    fout_macro_list = []
    var_off_list = []
    while fin_line:
        fin_line = fin_file.readline().strip()
        fin_lst = fin_line.split('/')
        var_off = 0
        type_str = ''
        fin_index = 0
        fin_lst_len = len(fin_lst)
        # Ensure there are at least two members
        if fin_lst_len > 1:
            while fin_index < fin_lst_len:
                if(fin_index == 0):
                    vaild_line =  symbol_size_dict[fin_lst[0]]
                    fin_index += 1
                else:
                    # Search based on the type code
                    vaild_line = ergodic_lines_with_string_v1(var_content_lines, type_str)
                ergodic_res = ergodic_lines_with_string_v2(var_content_lines, var_content_lines_len, vaild_line, fin_lst[fin_index], type_str)
                if ergodic_res[0] != '': # Matched the type code
                    type_str = '<1><%s>'%(ergodic_res[0])
                if ergodic_res[1] != '': # Matched the offset
                    var_off += int(ergodic_res[1])
                if ergodic_res[2] != '':
                    fin_index += 1
                if ergodic_res[0] == '' and ergodic_res[0] == '' and ergodic_res[0] == '':
                    not_found_str = "\033[31mnot found symbol off: " + fin_line + "\033[0m"
                    print(not_found_str)
                    break
            if fin_index == fin_lst_len: # Retrieve successfully
                macro_name = format_deal_v0(fin_lst[fin_lst_len-1], fin_lst[0])
                macro_name_new = check_and_rename(macro_name, fout_macro_list)
                macro_name_new = macro_name_new + chip_id_name_v1
                #match = re.search(r'_t(\d+).h', fout_name)
                #if match:
                    #macro_name_new = macro_name_new + '_T' + match.group(1)
                fout_macro_list.append(macro_name_new)
                fout_annotation_list.append('// '+fin_line+'\n')
                var_off_list.append(str(format(var_off,'#X')))
            # print(var_off)
    write_content_to_file(fout_file_path, fout_annotation_list, fout_macro_list, var_off_list)
    fin_file.close()

#start_time = time.time()
print('symbol_offset_parse.py running...')
symbol_offset_parse()
print('Execution of symbol_offset_parse.py complete')
#end_time = time.time()
#print("time use:", end_time - start_time)