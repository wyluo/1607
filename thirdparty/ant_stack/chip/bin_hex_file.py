#!/usr/bin/env python
#encoding: utf-8
import binascii
import sys
import symbol_table_parse
import os
import time

#chip name
chip = "" + str(sys.argv[1])
out_patch= "./out/" + str(sys.argv[1]) + "/"

#file name
BT_HEADER_DEF = "__ANT_STACK_" + chip + "_H__"
patch_header_name = "ant_stack_" + chip + ".h"

#def reverse(s):
#    if len(s) < 1:
#        return s
#    return reverse(s[1:]) +s[0]

#reverse bytes order between big endian and small endian
def big_small_end_convert(data):
    return binascii.hexlify(binascii.unhexlify(data)[::-1])


def main():
    fin = open(out_patch +'patch.bin', 'rb')
    fout = open(out_patch + patch_header_name, 'w')
    hexstr = binascii.b2a_hex(fin.read())
    counter = 0
    fout.write("\n/*******************************************************************************************************************************/\n")
    fout.write("/*********************************************bt patch data header file***********************************************************/\n")
    fout.write("\n#ifndef  " + BT_HEADER_DEF + "\n" + "#define  " + BT_HEADER_DEF+ "\n")
    fout.write("\n")
    fout.write("const uint32_t ant_stack_" + chip + "[] = {\n")

    while counter < len(hexstr):
        fout.write("    0x" + bytes.decode(big_small_end_convert(hexstr[counter:counter+8])) + ",\n")
        counter = counter + 8

    fout.write("};\n\n")

    fin.close()
    fout.close()
    symbol_table_parse.symbol_parse(str(sys.argv[1]))
    fout = open(out_patch + patch_header_name, 'a+')

    git_log_io = os.popen('git log -1')
    git_lines = git_log_io.readlines()
    git_list = []
    git_message = ''

    fout.write('\n')
    for line in git_lines:
        if line.replace('\n',''):
            git_list.append(line.replace('\n',''))
            fout.write('//' + line.replace('\n','') + '\n')

    if len(git_list) >= 4:
        for line in git_list[3:]:
            git_message += line.strip() + ' '

    git_name_io = os.popen('git config user.name')
    git_name = git_name_io.read().replace('\n','')

    patch_name = "ANT_STACK_" + str(sys.argv[1])
    patch_name = patch_name.upper()

    ljust_len = 40

    if len(git_list) > 0:
        fout.write('\n')
        fout.write("#ifndef  " + patch_name +"_COMMIT_ID\n")
        fout.write("#define  " + patch_name +"_COMMIT_ID".ljust(ljust_len)+ '"' + git_list[0] + '"\n' )
        fout.write("#endif\n")
        fout.write("#ifndef  " + patch_name +"_COMMIT_AUTHOR\n")
        fout.write("#define  " + patch_name +"_COMMIT_AUTHOR".ljust(ljust_len)+ '"' + git_list[1] + '"\n')
        fout.write("#endif\n")
        fout.write("#ifndef  " + patch_name +"_COMMIT_DATE\n")
        fout.write("#define  " + patch_name +"_COMMIT_DATE".ljust(ljust_len)+ '"' + git_list[2] + '"\n' )
        fout.write("#endif\n")
        fout.write("#ifndef  " + patch_name +"_COMMIT_MESSAGE\n")
        fout.write("#define  " + patch_name +"_COMMIT_MESSAGE".ljust(ljust_len)+ '"' + git_message + '"\n' )
        fout.write("#endif\n")

        fout.write("#ifndef  " + patch_name +"_BUILD_TIME\n")
        fout.write("#define  " + patch_name +"_BUILD_TIME".ljust(ljust_len)+ '"' + time.strftime("%Y-%m-%d %H:%M:%S", time.localtime()) + '"\n' )
        fout.write("#endif\n")

        fout.write("#ifndef  " + patch_name +"_BUILD_OWNER\n")
        fout.write("#define  " + patch_name +"_BUILD_OWNER".ljust(ljust_len)+ '"' + git_name + '"\n' )
        fout.write("#endif\n")

    fout.write("\n#endif\n")

    fout.close()


main()
