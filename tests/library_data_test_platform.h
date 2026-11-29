#pragma once
#include <stddef.h>
#include <string.h>

#define READ 0
#define WRITE 1
#define CREATEMODE_FILE 1

int Bfile_CloseFile_OS(int handle);
int Bfile_CreateEntry_OS(const unsigned short* filename, int mode, size_t* size);
int Bfile_DeleteEntry(const unsigned short* filename);
int Bfile_GetFileSize_OS(int handle);
int Bfile_OpenFile_OS(const unsigned short* filename, int mode, int nullValue);
int Bfile_ReadFile_OS(int handle, void* buffer, int size, int readPosition);
int Bfile_WriteFile_OS(int handle, const void* buffer, int size);
void Bfile_StrToName_ncpy(unsigned short* destination, const char* source, size_t length);
