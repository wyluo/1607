#!/usr/bin/env python
#encoding: utf-8
import binascii
import sys

#out_patch= "./out/" + str(sys.argv[1]) + "/"
filter_tab = ["patch_info", "patch_table", "__patch_data_start__", "__patch_data_end__", "__patch_usr_data_start__", "__patch_usr_data_end__"]




def symbol_parse(tapeout_version):
    out_patch= "./out/" + tapeout_version + "/"
    chip = "" + tapeout_version
    patch_header_name = "ant_stack_" + chip + ".h"

    fin = open(out_patch +'patch_symbol_raw.txt', 'r')
    fout = open(out_patch +'patch_symbol_parsed.txt', 'w')
    fout_bt_patch_h = open(out_patch + patch_header_name, 'a+')
    fout_bt_patch_h.write('\n\n\n')
    temp_line = []
    text_line = "init_val"
    filter_flg = "false"
    while text_line:
        text_line = fin.readline()
        text_line = text_line.strip('\r\n')
        if text_line != '':
            for filter_elt in filter_tab:
                if(filter_elt == text_line[11:]):
                    filter_flg = "true"
            if((text_line[9:10] == 'D' or text_line[9:10] == 'd') and filter_flg == "false"):
                parsed_line = text_line[11:].ljust(45) + ' = ' +'0x'+ text_line[0:8] + ' ;'
                fout.write(parsed_line + '\n')
                parsed_val = (text_line[11:] + '_'+ tapeout_version + '_addr').ljust(70) + '  ' +'0x'+ text_line[0:8]
                parsed_val_cap = parsed_val.upper()
                parsed_line_bt_patch_h = '#define ' + parsed_val_cap
                fout_bt_patch_h.write(parsed_line_bt_patch_h + '\n')
            filter_flg = "false"
    fout_bt_patch_h.write('\n\n')
    fin.close()
    fout.close()
    fout_bt_patch_h.close()










