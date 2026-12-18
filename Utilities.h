#ifndef UTILITIES_H
#define UTILITIES_H
//-------------------------------------------------------------------------------------------------
#define STRINGLENGTH 1024
#define SUPERSTRINGLENGTH 40960
#define SUPERSUPERSTRINGLENGTH 1048576
//----Initial size of a StringParts array. Tokenize enlarges it as needed.
#define INITIAL_STRING_PARTS 64

typedef char String[STRINGLENGTH];
typedef char SuperString[SUPERSTRINGLENGTH];
typedef char SuperSuperString[SUPERSUPERSTRINGLENGTH];
//----A NULL-terminated array of pointers into a tokenized string. Made by Tokenize, freed by 
//----FreeStringParts.
typedef char ** StringParts;
//-------------------------------------------------------------------------------------------------
int GetSZSStatusReporting(void);
void SetSZSStatusReporting(int UseSZSStatusReporting);
void ReportError(const char * SZSStatus,char * ErrorDetails,int Exit);
void CodingError(char * ErrorMessage);

void ChangeStringIndex(int* Index,int Change);
void ExtendString(char ** ToExtend,char * ByThis, int * AllocatedLength);
void MakeBuffer(char ** Buffer,int * BufferSize);
void ExtendAndFree(char ** Buffer,char * WithThisToFree,int * BufferSize);
char * BufferReturn(char ** Buffer,char * UserBuffer);
void Free(void ** Memory);
void * Malloc(size_t Size);
void * Realloc(void * OldMemory,size_t Size);

char * CopyHeapString(char * String);
int MinimumOfInt(int I1,int I2);
double MinimumOfDouble(double D1,double D2);
int MaximumOfInt(int I1,int I2);
double MaximumOfDouble(double D1,double D2);
void SeedRand(int Seed);
long RandomInRange(long Lowest,long Highest,int Seed);
int NameInList(char * Name,char * List);
int RemoveNameFromList(char * Name,char * List);
int Tokenize(char * BigString,StringParts * SmallParts,char * Delimiters);
void FreeStringParts(StringParts * Parts);
int UniquifyStringParts(StringParts Parts);

void PrintTimeStamp(char * Message);
void Trim(char * TheString);
void StringToLower(char * TheString);
int RunSystemCommand(char * Command);
//-------------------------------------------------------------------------------------------------
#endif
