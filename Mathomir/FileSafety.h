#pragma once
//safety helpers without MFC dependency, so that they can be unit tested (see tests folder)

#include <windows.h>
#include <stdio.h>
#include <string>

//writes to a temporary file first; on failure the existing file at 'path' is left untouched
inline bool WriteFileSafely(const char* path, const void* data, size_t len)
{
	std::string tmp=std::string(path)+".tmp";
	FILE *fil=fopen(tmp.c_str(),"wb");
	if (!fil) return false;
	bool ok=(fwrite(data,1,len,fil)==len);
	if (fclose(fil)!=0) ok=false;
	if (ok) ok=(MoveFileExA(tmp.c_str(),path,MOVEFILE_REPLACE_EXISTING)!=0);
	if (!ok) remove(tmp.c_str());
	return ok;
}

//links of these kinds may be opened without asking; anything else could run a program
inline bool IsWebLink(const char* target)
{
	return (_strnicmp(target,"http://",7)==0) ||
		(_strnicmp(target,"https://",8)==0) ||
		(_strnicmp(target,"mailto:",7)==0);
}
