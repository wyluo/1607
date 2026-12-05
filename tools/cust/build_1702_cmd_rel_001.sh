#!/bin/bash
echo -e "release sdk"
rm build_err.log
rm -rf $LIB_DIR

./tools/cust/build_1702_cmd_01.sh best1702 best1702_ibrt cp_decode_customer null null null release null compress_ota fs=1 interval=7.5 
./tools/cust/build_1702_cmd_01.sh best1702 best1702_ibrt cp_decode_customer null null null release auto_test compress_ota dongle fs=1 interval=7.5 sdk=1 iap2=1