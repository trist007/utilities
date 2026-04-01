#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <stdio.h>
#include <stdint.h>

typedef uint32_t uint32;

typedef struct read_file_result
{
    uint32 ContentsSize;
    void *Contents;
} read_file_result;

void
FreeFileMemory(void *Memory)
{
    if(Memory)
    {
        VirtualFree(Memory, 0, MEM_RELEASE);
    }
}

read_file_result
ReadEntireFile(const char *filename)
{
    read_file_result Result = {};
    
    HANDLE FileHandle = CreateFileA(filename, GENERIC_READ, FILE_SHARE_READ, 0, OPEN_EXISTING, 0, 0);
    if(FileHandle != INVALID_HANDLE_VALUE)
    {
        LARGE_INTEGER FileSize;
        if(GetFileSizeEx(FileHandle, &FileSize))
        {
            uint32 FileSize32 = (uint32)FileSize.QuadPart;
            Result.Contents = VirtualAlloc(0, FileSize32, MEM_RESERVE|MEM_COMMIT, PAGE_READWRITE);
            if(Result.Contents)
            {
                DWORD BytesRead;
                if(ReadFile(FileHandle, Result.Contents, FileSize32, &BytesRead, 0) &&
                   (FileSize32 == BytesRead))
                {
                    // NOTE(casey): File read successfully
                    Result.ContentsSize = FileSize32;
                }
                else
                {                    
                    // TODO(casey): Logging
                    FreeFileMemory(Result.Contents);
                    Result.Contents = 0;
                }
            }
            else
            {
                // TODO(casey): Logging
            }
        }
        else
        {
            // TODO(casey): Logging
        }
        
        CloseHandle(FileHandle);
    }
    else
    {
        // TODO(casey): Logging
    }
    
    return(Result);
}

int
ConvertFile(const char *filename)
{
    read_file_result file = ReadEntireFile(filename);
    
    if(!file.Contents)
    {
        printf("Failed to read file: %s\n", filename);
        return(1);
    }
    
    printf("Read %u bytes\n", file.ContentsSize);
    
    // Count how many \n are bare
    char *src = (char *)file.Contents;
    uint32 newlines = 0;
    
    for(uint32 i = 0;
        i < file.ContentsSize;
        i++)
    {
        if(src[i] == '\n' && (i == 0 || src[i-1] != '\r'))
        {
            newlines++;
        }
    }
    
    // Allocate output buffer
    uint32 outSize = file.ContentsSize + newlines;
    char *out = (char *)VirtualAlloc(0, outSize, MEM_RESERVE | MEM_COMMIT, PAGE_READWRITE);
    
    if(!out)
    {
        printf("Failed to allocate output buffer\n");
        FreeFileMemory(file.Contents);
        return(1);
    }
    
    // Copy inserting \r before bare \n
    char *dst = out;
    for(uint32 i = 0;
        i < file.ContentsSize;
        i++)
    {
        if(src[i] == '\n' && (i == 0 || src[i-1] != '\r'))
        {
            *dst++ = '\r';
        }
        *dst++ = src[i];
    }
    
    // Write output back to the same file
    HANDLE outHandle = CreateFileA(filename, GENERIC_WRITE, 0, 0, CREATE_ALWAYS, 0, 0);
    if(outHandle != INVALID_HANDLE_VALUE)
    {
        DWORD BytesWritten;
        WriteFile(outHandle, out, outSize, &BytesWritten, 0);
        CloseHandle(outHandle);
        printf("Wrote %u bytes\n", outSize);
    }
    else
    {
        printf("Failed to open file for writing\n");
    }
    
    FreeFileMemory(file.Contents);
    VirtualFree(out, 0, MEM_RELEASE);
}

int main(int argc,char **argv)
{
    if(argc < 2)
    {
        printf("Usage: %s <filename>\n", argv[0]);
        return(1);
    }
    
    for(int i = 1;
        i < argc;
        i++)
        
    {
        WIN32_FIND_DATAA findData;
        HANDLE findHandle = FindFirstFileA(argv[i], &findData);
        
        if(findHandle == INVALID_HANDLE_VALUE)
        {
            printf("No files found matching: %s\n", argv[i]);
            continue;
        }
        
        do
        {
            printf("Converting: %s\n", findData.cFileName);
            ConvertFile(findData.cFileName);
        }
        while(FindNextFileA(findHandle, &findData));
        
        FindClose(findHandle);
        
    }
    
    
    return(0);
}