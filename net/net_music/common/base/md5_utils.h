#ifndef __MD5_UTILS_H__
#define __MD5_UTILS_H__

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

//---------------------------------------------------------------------------------------------------------------------------
/*!	@struct		MD5Context
	@abstract	Structure used for context between MD5 calls.
*/

typedef struct
{
    uint32_t buf[4];
    uint32_t bytes[2];
    uint32_t in[16];

} MD5Context;
#ifndef MD5_CTX
#define MD5_CTX MD5Context
#endif

#if 0
int MD5_Init(MD5_CTX *c);
int MD5_Update(MD5_CTX *c, const void *data, unsigned long len);
int MD5_Final(unsigned char *md, MD5_CTX *c);
#endif


//---------------------------------------------------------------------------------------------------------------------------
/*!	@function	MD5
	@abstract	Convenience routine to generate an MD5 from a single buffer of data.
*/

typedef void (*MD5Func)(const void* inSourcePtr, size_t inSourceSize, uint8_t outKey[16]);

void MD5OneShot(const void* inSourcePtr, size_t inSourceSize, uint8_t outKey[16]);
void MD5OneShot_V1(const void* inSourcePtr, size_t inSourceSize, uint8_t outKey[16]);

//---------------------------------------------------------------------------------------------------------------------------
/*!	@function	md5_init
	@abstract	Initializes the MD5 message digest.
*/

void md5_init(MD5Context* context);

//---------------------------------------------------------------------------------------------------------------------------
/*!	@function	md5_update
	@abstract	Updates the MD5 message digest with the specified data.
*/

typedef void (*MD5UpdateFunc)(MD5Context* context, void const* inBuf, size_t len);

void md5_update(MD5Context* context, void const* inBuf, size_t len);
void MD5Update_V1(MD5Context* context, void const* inBuf, size_t len);

//---------------------------------------------------------------------------------------------------------------------------
/*!	@function	md5_final
	@abstract	Finalizes and generates the resulting message digest.
*/

typedef void (*MD5FinalFunc)(uint8_t digest[16], MD5Context* context);

void md5_final(uint8_t digest[16], MD5Context* context);
void MD5Final_V1(uint8_t digest[16], MD5Context* context);


#define MD5_Init    md5_init
#define MD5_Update  md5_update
#define MD5_Final   md5_final

#ifdef __cplusplus
}
#endif

#endif /* __MD5_UTILS_H__ */
