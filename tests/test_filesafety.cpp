#include <windows.h>
#include <stdio.h>
#include <string.h>
#include "../Mathomir/FileSafety.h"

static int failures=0;
#define CHECK(x) do { if (!(x)) { printf("FAIL line %d: %s\n",__LINE__,#x); failures++; } } while (0)

static bool Contains(const char* path, const char* expected)
{
	char buf[64]={0};
	FILE* f=fopen(path,"rb");
	if (!f) return false;
	fread(buf,1,sizeof(buf)-1,f);
	fclose(f);
	return strcmp(buf,expected)==0;
}

int main()
{
	const char* path="safesave.mom";
	DeleteFileA(path);

	CHECK(WriteFileSafely(path,"first",5));
	CHECK(Contains(path,"first"));

	CHECK(WriteFileSafely(path,"second",6));
	CHECK(Contains(path,"second"));

	//the target is locked, so it cannot be replaced
	HANDLE lock=CreateFileA(path,GENERIC_READ,0,NULL,OPEN_EXISTING,0,NULL);
	CHECK(!WriteFileSafely(path,"third",5));
	CloseHandle(lock);
	CHECK(Contains(path,"second"));
	CHECK(GetFileAttributesA("safesave.mom.tmp")==INVALID_FILE_ATTRIBUTES);

	//a read-only file is not overwritten
	SetFileAttributesA(path,FILE_ATTRIBUTE_READONLY);
	CHECK(!WriteFileSafely(path,"third",5));
	CHECK(Contains(path,"second"));
	SetFileAttributesA(path,FILE_ATTRIBUTE_NORMAL);

	DeleteFileA(path);

	CHECK(IsWebLink("https://a.no"));
	CHECK(IsWebLink("HTTP://a.no"));
	CHECK(IsWebLink("mailto:a@b.no"));
	CHECK(!IsWebLink("calc.exe"));
	CHECK(!IsWebLink("C:\\x.bat"));
	CHECK(!IsWebLink("\\\\host\\share\\x.exe"));
	CHECK(!IsWebLink("file:///C:/x.exe"));
	CHECK(!IsWebLink(" https://a.no"));
	CHECK(!IsWebLink(""));

	printf(failures?"%d checks failed\n":"all checks passed\n",failures);
	return failures?1:0;
}
