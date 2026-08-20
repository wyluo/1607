static const unsigned int expectedOutputData1_len = 20;

static unsigned char expectedOutputData1[] __attribute__((aligned(16))) = {

  0x17, 0x01, 0x03, 0x00, 0x31, 0x32, 0x7b, 0x09, 0x19, 0x42, 0x05, 0x00,
  0xe6, 0x00, 0x06, 0x00, 0x2f, 0x00, 0x01, 0x00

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