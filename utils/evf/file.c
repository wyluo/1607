
#include "evf_api.h"
#include <stdio.h>
 //
#if STD_FILE_API
FILE* fopen(const char* __filename, const char* __modes) {
	return evf_api_fopen(__filename, __modes);
}
int fclose(FILE* __stream) {
	return evf_api_fclose(__stream);
}
size_t fread(void* __ptr, size_t __size, size_t __n, FILE* __stream) {
	return evf_api_fread(__ptr, __size, __n, __stream);
}
int fseek(FILE* __stream, long int __off, int __whence) {
	return evf_api_fseek(__stream, __off, __whence);
}
size_t fwrite(const void* ptr, size_t size, size_t nmemb, FILE* __stream) {
	return evf_api_fwrite(ptr, size, nmemb, __stream);
}
off_t ftell(FILE* __stream) {
	return evf_api_ftell(__stream);
}
int feof(FILE* __stream) {
	return evf_api_feof(__stream);
}
int ferror(FILE* __stream) {
	return evf_api_ferror(__stream);
}

size_t fget(void* __ptr, size_t __size, size_t __n, FILE* __stream) {
	return evf_api_fget(__ptr, __size, __n, __stream);
}
/*long fsize(FILE* __stream) {
	return evf_api_flength((evfile_t*)__stream);
}*/

/*const char* evf_api_fname(FILE* __stream) {
	return evf_fname((evfile_t*)__stream);
}*/
#if 0
#include "string.h"
void file_api_test(void)
{
	char temp_read[128]={0};
	//char temp_write[32];
	FILE* fp_wr;
	FILE* fp_rd;
	int ret;
#if 0
	strcpy(temp_write,"this is tangjing.txt");
	fp_wr=fopen("fatfs:/TANGJIN.txt", "w");
	printf("fp_wr=0x%x\r\n",(int)fp_wr);

	ret = fwrite(temp_write, strlen(temp_write)+1,1, fp_wr);
	printf("write ret=%d\r\n",ret);

	fseek(fp_wr,0,SEEK_SET);
	ret = fread( temp_read,1,64,fp_wr);
	printf("ret=%d,read data:%s\r\n",ret,temp_read);
	
	fclose(fp_wr);

	fp_rd=fopen("fatfs:/test_file.txt","w");
	printf("fp_rd=0x%x\r\n",(int)fp_rd);
	strcpy(temp_write,"this is test_file.txt");
	ret = fwrite(temp_write, strlen(temp_write)+1,1, fp_rd);
	printf("write ret=%d\r\n",ret);

	fseek(fp_rd,0,SEEK_SET);
	ret = fread( temp_read,1,64,fp_rd);
	printf("ret=%d,read data:%s\r\n",ret,temp_read);

	fclose(fp_rd);
#endif

	fp_rd=fopen("fatfs:/test_file.txt","r");
	memset(temp_read,0x00,sizeof(temp_read));
	ret = fread( temp_read,1,4,fp_rd);
	printf("ret=%d,read data:%s\r\n",ret,temp_read);

	fp_wr = fopen("fatfs:/TANGJIN.txt", "w");
	//strcpy(temp_write,"test write TANGJIN.txt");
	//ret = fwrite(temp_write, strlen(temp_write)+1,1, fp_wr);
	//printf("write ret=%d\r\n",ret);
	memset(temp_read,0x00,sizeof(temp_read));
	ret = fread( temp_read,1,4,fp_rd);
	printf("ret=%d,read data:%s\r\n",ret,temp_read);

	fclose(fp_rd);
	fclose(fp_wr);
}
#endif
#endif
