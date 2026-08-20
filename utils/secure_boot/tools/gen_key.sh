#!/bin/bash

set -e

MAX_KEY_IDX=3

OPT_RSA=
OPT_ED=
KEY_IDX=0

RAW_FORMAT=0
ENCRYPT_KEY=1

DEFAULT_OPT_STR=
if [ "x$RAW_FORMAT" = "x1" ]; then
    DEFAULT_OPT_STR="raw"
else
    DEFAULT_OPT_STR="noraw"
fi
if [ "x$ENCRYPT_KEY" = "x1" ]; then
    DEFAULT_OPT_STR="$DEFAULT_OPT_STR pass"
else
    DEFAULT_OPT_STR="$DEFAULT_OPT_STR nopass"
fi

while [ "x$#" != "x0" ]; do
    OPT=$1
    shift
    case $OPT in
    rsa) ;&
    rsa3072) OPT_RSA=3072 ;;
    rsa2048) OPT_RSA=2048 ;;
    ed) ;&
    ed25519) OPT_ED=25519 ;;
    [0-${MAX_KEY_IDX}]) KEY_IDX=$OPT ;;
    raw) RAW_FORMAT=1 ;;
    noraw) RAW_FORMAT= ;;
    pass) ENCRYPT_KEY=1 ;;
    nopass) ENCRYPT_KEY= ;;
    *) echo "Unknown option: $OPT"; exit 1 ;;
    esac
done

if [ "x${OPT_RSA}${OPT_ED}" = "x" ]; then
    echo "Usage:"
    echo -e "\t`basename $0` [ rsa | rsa3072 | rsa2048 | ed | ed25519 ] [ <keyIndex(0-${MAX_KEY_IDX})> ]"
    echo -e "\t\t[ raw | noraw ] [ pass | nopass ]"
    echo -e "\nDefault options: $DEFAULT_OPT_STR"
    exit 0
fi

if [ "x$RAW_FORMAT" = "x1" ]; then
    OPT_RAW=-r
else
    OPT_RAW=
fi

if [ "x$ENCRYPT_KEY" = "x1" ]; then
    OPT_ENCRYPT=-aes-128-cbc
else
    OPT_ENCRYPT=
fi

KEY_DIR=chip_key
PRI_DIR=${KEY_DIR}/pri
PUB_DIR=${KEY_DIR}/pub

mkdir -p ${PRI_DIR}
mkdir -p ${PUB_DIR}

COMMENTS=<<EOF
EOF

if [ "x${OPT_RSA}" != "x" ]; then
    PRI_PREFIX=${PRI_DIR}/rsa${OPT_RSA}_pri_key${KEY_IDX}
    PUB_PREFIX=${PUB_DIR}/rsa${OPT_RSA}_pub_key${KEY_IDX}
    echo
    echo "=========================="
    echo "Generate ${PRI_PREFIX} ..."
    echo "=========================="
    openssl genpkey -outform PEM -algorithm RSA -pkeyopt rsa_keygen_bits:${OPT_RSA} -pkeyopt rsa_keygen_pubexp:65537 ${OPT_ENCRYPT} -out ${PRI_PREFIX}.pem
    echo "=========================="
    echo "Generate ${PUB_PREFIX} ..."
    echo "=========================="
    openssl pkey -in ${PRI_PREFIX}.pem -pubout -outform PEM -out ${PUB_PREFIX}.pem
    java -cp DumpPublicKey/bcprov-jdk15on-152.jar:DumpPublicKey/ DumpPublicKey ${OPT_RAW} ${PUB_PREFIX}.pem ${PUB_PREFIX}.bin > ${PUB_PREFIX}_c.txt
    echo "=========================="
    echo "Done"
    echo "=========================="
    echo
fi

if [ "x${OPT_ED}" != "x" ]; then
    PRI_PREFIX=${PRI_DIR}/ed25519_pri_key${KEY_IDX}
    PUB_PREFIX=${PUB_DIR}/ed25519_pub_key${KEY_IDX}
    echo
    echo "=========================="
    echo "Generate ${PRI_PREFIX} ..."
    echo "=========================="
    openssl genpkey -algorithm ED25519 ${OPT_ENCRYPT} -out ${PRI_PREFIX}.pem
    echo "=========================="
    echo "Generate ${PUB_PREFIX} ..."
    echo "=========================="
    openssl pkey -in ${PRI_PREFIX}.pem -pubout -outform PEM -out ${PUB_PREFIX}.pem
    openssl pkey -pubin -in ${PUB_PREFIX}.pem -text -noout > ${PUB_PREFIX}.tmp
    cat ${PUB_PREFIX}.tmp | sed -n '/:[0-9a-fA-F]\{2\}$/ {s/\([0-9a-fA-F]\{2\}\)$/0x\1,/}; /[0-9a-fA-F]\{2\}:/ {s/\([0-9a-fA-F]\{2\}\):/0x\1, /g; p;}' | awk 'BEGIN { print "    {"; } END { print "    },"; } { print "    "$0; }' | sed 's/ \+$//' > ${PUB_PREFIX}_c.txt
    cat ${PUB_PREFIX}.tmp | grep -e ':[0-9a-fA-F]\{2\}' | sed 's/:/ /g' | xxd -r -p - > ${PUB_PREFIX}.bin
    rm ${PUB_PREFIX}.tmp
    echo "=========================="
    echo "Done"
    echo "=========================="
    echo
fi

