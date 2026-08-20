static const unsigned int expectedOutputData1_len = 24;

static unsigned char expectedOutputData1[] __attribute__((aligned(16))) = {

  0xc5, 0x0a, 0xd2, 0x08, 0xf6, 0x0a, 0xbb, 0x09, 0x68, 0x09, 0xb0, 0x0b,
  0x49, 0x0c, 0x79, 0x0b, 0x1c, 0x0b, 0xca, 0x0a, 0x74, 0x0a, 0x85, 0x0a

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