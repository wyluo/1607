static const unsigned int expectedOutputData1_len = 10;

static unsigned char expectedOutputData1[] __attribute__((aligned(16))) = {

  0x83, 0x80, 0x05, 0x99, 0xdb, 0x80, 0x83, 0x80, 0x80, 0x80

};

static unsigned char* expectedOutputs[] = {

  expectedOutputData1,

};

static unsigned int expectedOutputLengths[] = {

  expectedOutputData1_len,

};

static uint8_t outputData1[sizeof(expectedOutputData1)] __attribute__((aligned(16)));

static unsigned char* outputs[] = {

  outputData1,

};