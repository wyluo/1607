cur_dir := $(dir $(lastword $(MAKEFILE_LIST)))

OBJS += $(patsubst $(cur_dir)%,%,$(wildcard $(cur_dir)crypto/aes/*.c))
OBJS += $(patsubst $(cur_dir)%,%,$(wildcard $(cur_dir)crypto/asn1/*.c))
OBJS += $(patsubst $(cur_dir)%,%,$(wildcard $(cur_dir)crypto/async/*.c))
OBJS += $(patsubst $(cur_dir)%,%,$(wildcard $(cur_dir)crypto/async/arch/*.c))
OBJS += $(patsubst $(cur_dir)%,%,$(wildcard $(cur_dir)crypto/bio/*.c))
OBJS += $(patsubst $(cur_dir)%,%,$(wildcard $(cur_dir)crypto/bn/*.c))
OBJS += $(patsubst $(cur_dir)%,%,$(wildcard $(cur_dir)crypto/buffer/*.c))
OBJS += $(patsubst $(cur_dir)%,%,$(wildcard $(cur_dir)crypto/conf/*.c))
OBJS += $(patsubst $(cur_dir)%,%,$(wildcard $(cur_dir)crypto/dh/*.c))
OBJS += $(patsubst $(cur_dir)%,%,$(wildcard $(cur_dir)crypto/dso/*.c))
OBJS += $(patsubst $(cur_dir)%,%,$(wildcard $(cur_dir)crypto/evp/*.c))
OBJS += $(patsubst $(cur_dir)%,%,$(wildcard $(cur_dir)crypto/pem/*.c))
OBJS += $(patsubst $(cur_dir)%,%,$(wildcard $(cur_dir)crypto/pkcs12/*.c))
OBJS += $(patsubst $(cur_dir)%,%,$(wildcard $(cur_dir)crypto/rsa/*.c))
OBJS += $(patsubst $(cur_dir)%,%,$(wildcard $(cur_dir)crypto/x509/*.c))
OBJS += $(patsubst $(cur_dir)%,%,$(wildcard $(cur_dir)crypto/x509v3/*.c))
OBJS += $(patsubst $(cur_dir)%,%,$(wildcard $(cur_dir)crypto/err/*.c))
OBJS += $(patsubst $(cur_dir)%,%,$(wildcard $(cur_dir)crypto/hmac/*.c))
OBJS += $(patsubst $(cur_dir)%,%,$(wildcard $(cur_dir)crypto/kdf/*.c))
OBJS += $(patsubst $(cur_dir)%,%,$(wildcard $(cur_dir)crypto/modes/*.c))
OBJS += $(patsubst $(cur_dir)%,%,$(wildcard $(cur_dir)crypto/objects/*.c))
OBJS += $(patsubst $(cur_dir)%,%,$(wildcard $(cur_dir)crypto/rand/*.c))
OBJS += $(patsubst $(cur_dir)%,%,$(wildcard $(cur_dir)crypto/store/*.c))
OBJS += $(patsubst $(cur_dir)%,%,$(wildcard $(cur_dir)crypto/sha/*.c))
OBJS += $(patsubst $(cur_dir)%,%,$(wildcard $(cur_dir)crypto/lhash/*.c))
OBJS += $(patsubst $(cur_dir)%,%,$(wildcard $(cur_dir)crypto/md5/*.c))
OBJS += $(patsubst $(cur_dir)%,%,$(wildcard $(cur_dir)crypto/ripemd/*.c))
OBJS += $(patsubst $(cur_dir)%,%,$(wildcard $(cur_dir)crypto/whrlpool/*.c))
OBJS += $(patsubst $(cur_dir)%,%,$(wildcard $(cur_dir)crypto/pkcs7/*.c))
OBJS += $(patsubst $(cur_dir)%,%,$(wildcard $(cur_dir)crypto/ui/*.c))
OBJS += $(patsubst $(cur_dir)%,%,$(wildcard $(cur_dir)crypto/ocsp/*.c))
OBJS += $(patsubst $(cur_dir)%,%,$(wildcard $(cur_dir)ssl/*.c))
OBJS += $(patsubst $(cur_dir)%,%,$(wildcard $(cur_dir)ssl/statem/*.c))
OBJS += $(patsubst $(cur_dir)%,%,$(wildcard $(cur_dir)ssl/record/*.c))
# OBJS += $(patsubst $(cur_dir)%,%,$(wildcard $(cur_dir)crypto/des/*.c))

OBJS += crypto/cpt_err.c
OBJS += crypto/cryptlib.c
OBJS += crypto/ctype.c
OBJS += crypto/cversion.c
OBJS += crypto/ebcdic.c
OBJS += crypto/ex_data.c
OBJS += crypto/getenv.c
OBJS += crypto/init.c
OBJS += crypto/txt_db/txt_db.c
OBJS += crypto/mem.c
OBJS += crypto/mem_clr.c
OBJS += crypto/mem_dbg.c
OBJS += crypto/mem_sec.c
# OBJS += crypto/o_dir.c
OBJS += crypto/o_fips.c
OBJS += crypto/o_fopen.c
OBJS += crypto/o_init.c
OBJS += crypto/o_str.c
OBJS += crypto/o_time.c
OBJS += crypto/stack/stack.c
OBJS += crypto/threads_none.c
OBJS += crypto/threads_pthread.c
OBJS += crypto/threads_win.c
OBJS += crypto/uid.c


OBJS += crypto/des/cbc_cksm.c
OBJS += crypto/des/cbc_enc.c
OBJS += crypto/des/cfb64ede.c
OBJS += crypto/des/cfb64enc.c
OBJS += crypto/des/cfb_enc.c
OBJS += crypto/des/des_enc.c
OBJS += crypto/des/ecb3_enc.c
OBJS += crypto/des/ecb_enc.c
OBJS += crypto/des/fcrypt.c
OBJS += crypto/des/fcrypt_b.c
OBJS += crypto/des/ofb64ede.c
OBJS += crypto/des/ofb64enc.c
OBJS += crypto/des/ofb_enc.c
OBJS += crypto/des/pcbc_enc.c
OBJS += crypto/des/qud_cksm.c
OBJS += crypto/des/rand_key.c
OBJS += crypto/des/set_key.c
OBJS += crypto/des/str2key.c
OBJS += crypto/des/xcbc_enc.c


OBJS += crypto/ec/curve25519.c
OBJS += crypto/ec/curve448/arch_32/f_impl.c
OBJS += crypto/ec/curve448/curve448.c
OBJS += crypto/ec/curve448/curve448_tables.c
OBJS += crypto/ec/curve448/eddsa.c
OBJS += crypto/ec/curve448/f_generic.c
OBJS += crypto/ec/curve448/scalar.c

OBJS += crypto/ec/ec2_oct.c
OBJS += crypto/ec/ec2_smpl.c
OBJS += crypto/ec/ec_ameth.c
OBJS += crypto/ec/ec_asn1.c
OBJS += crypto/ec/ec_check.c
OBJS += crypto/ec/ec_curve.c
OBJS += crypto/ec/ec_cvt.c
OBJS += crypto/ec/ec_err.c
OBJS += crypto/ec/ec_key.c
OBJS += crypto/ec/ec_kmeth.c
OBJS += crypto/ec/ec_lib.c
OBJS += crypto/ec/ec_mult.c
OBJS += crypto/ec/ec_oct.c
OBJS += crypto/ec/ec_pmeth.c
OBJS += crypto/ec/ec_print.c
OBJS += crypto/ec/ecdh_kdf.c
OBJS += crypto/ec/ecdh_ossl.c
OBJS += crypto/ec/ecdsa_ossl.c
OBJS += crypto/ec/ecdsa_sign.c
OBJS += crypto/ec/ecdsa_vrf.c
OBJS += crypto/ec/eck_prn.c
OBJS += crypto/ec/ecp_mont.c
OBJS += crypto/ec/ecp_nist.c
OBJS += crypto/ec/ecp_nistp224.c
OBJS += crypto/ec/ecp_nistp256.c
OBJS += crypto/ec/ecp_nistp521.c
OBJS += crypto/ec/ecp_nistputil.c
OBJS += crypto/ec/ecp_oct.c
OBJS += crypto/ec/ecp_smpl.c
OBJS += crypto/ec/ecx_meth.c


obj_c += $(OBJS)
src_obj := $(obj_c:.c=.o) $(obj_s:.S=.o) $(obj_cpp:.cpp=.o)
obj-y := $(src_obj)

DEFS := -DOPENSSL_USE_NODELETE -DL_ENDIAN -DOPENSSL_PIC
DEFS += -DOPENSSLDIR="\"/home/zy/test/openssl/dist/ssl\""
# DEFS += -DENGINESDIR="\"/home/zy/test/openssl/dist/lib/engines-1.1\""
# DEFS += -DNDEBUG
DEFS += -DNO_SYS_UN_H
DEFS += -DOPENSSL_NO_SOCK
DEFS += -DOPENSSL_NO_DGRAM
DEFS += -DOPENSSL_NO_UI_CONSOLE
DEFS += -DOPENSSL_NO_POSIX_IO
DEFS += -DOPENSSL_USE_IPV6=0

INCLUDES += -I$(src)
INCLUDES += -I$(src)/include
INCLUDES += -I$(src)/include/crypto
INCLUDES += -I$(src)/crypto/modes
INCLUDES += -I$(src)/crypto/ec/curve448
INCLUDES += -I$(src)/crypto/ec/curve448/arch_32
INCLUDES += -Iplatform/drivers

# ccflags-y += $(DEFS)
# ccflags-y += $(INCLUDES)

subdir-ccflags-y += $(DEFS)
subdir-ccflags-y += $(INCLUDES)





