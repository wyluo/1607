static const unsigned int expectedOutputData1_len = 12;

static unsigned char expectedOutputData1[] __attribute__((aligned(16))) = {

  0x96, 0x92, 0x96, 0x93, 0x93, 0x97, 0x99, 0x97, 0x96, 0x96, 0x95, 0x95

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
