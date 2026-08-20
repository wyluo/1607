#!/usr/bin/env python
#encoding: utf-8
import binascii
import sys
import re
import os

# py name
script_filename = os.path.basename(__file__)

#chip name
symbol_name = str(sys.argv[1])
out_name = str(sys.argv[2])
out_path= "./"

#file name

#def reverse(s):
#    if len(s) < 1:
#        return s
#    return reverse(s[1:]) +s[0]

#reverse bytes order between big endian and small endian
def big_small_end_convert(data):
    return binascii.hexlify(binascii.unhexlify(data)[::-1])

def symbol_parse():
    chip_id_name = ''
    match = re.search(r'symbol_(.*?)\.h', out_name)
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

    fin = open(out_path +'fw_symbol.txt', 'r')
    f_symbol_to_host = open(out_path +symbol_name, 'r')
    fout = open(out_path + out_name, 'w')
    fout.write("\n/*******************************************************************************************************************************/\n")
    fout.write("/*********************************************bt controller symbol**************************************************************/\n")
    fout.write("\n#ifndef  __BT_CONTROLLER_" + chip_id_name.upper() + "_SYMBOL_H__\n" + "#define  __BT_CONTROLLER_" + chip_id_name.upper() + "_SYMBOL_H__\n")
    fout.write("\n")
    fout.write('\n')
    symbol_line = "@@"
    while symbol_line:
        symbol_line = f_symbol_to_host.readline()
        symbol_line = symbol_line.strip()
        symbol_line = symbol_line.strip('\r\n')
        if symbol_line != '':
            text_line = "@@"
            fin.seek(0)
            while text_line:
                text_line = fin.readline()
                text_line = text_line.strip()
                text_line = text_line.strip('\r\n')
                if text_line != '':
                    if(symbol_line.lower() == text_line[11:].lower()):
                        #print text_line
                        parsed_val = (text_line[11:] + chip_id_name_v1 + '_addr').ljust(60) + '  ' +'0x'+ text_line[0:8]
                        parsed_val_cap = parsed_val.upper()
                        parsed_line_ant_stack_h = '#define ' + parsed_val_cap
                        fout.write(parsed_line_ant_stack_h + '\n')
                        break
            else:
                # not_found_str = 'not found symbol: ' + symbol_line
                not_found_str = "\033[31mnot found symbol: " + symbol_line + "\033[0m"
                print(not_found_str)

    fout.write("\n#endif")
    fin.close()
    fout.close()

symbol_parse()
