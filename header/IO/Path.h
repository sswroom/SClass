#ifndef _SM_IO_PATH
#define _SM_IO_PATH
#include "Data/DateTime.h"
#include "Text/StringBuilderUTF8.h"

namespace IO
{
	class Path
	{
	public:
		enum class PathType
		{
			Unknown,
			File,
			Directory
		};
		struct FindFileSession;

		static UTF8Char PATH_SEPERATOR;
		static UnsafeArray<const UTF8Char> ALL_FILES;
		static UIntOS ALL_FILES_LEN;

		static UnsafeArray<UTF8Char> GetTempFile(UnsafeArray<UTF8Char> buff, Text::CStringNZ fileName);
		static UnsafeArray<WChar> GetTempFileW(UnsafeArray<WChar> buff, UnsafeArray<const WChar> fileName);
		static Bool IsDirectoryExist(Text::CStringZ dir);
		static Bool IsDirectoryExistW(UnsafeArray<const WChar> dir);
		static Bool CreateDirectory(Text::CStringZ dir);
		static Bool CreateDirectoryW(UnsafeArray<const WChar> dir);
		static Bool RemoveDirectory(Text::CStringZ dir);
		static Bool RemoveDirectoryW(UnsafeArray<const WChar> dir);
		static Bool DeleteFile(Text::CStringZ fileName);
		static Bool DeleteFileW(UnsafeArray<const WChar> fileName);
		static IntOS FileNameCompare(Text::CStringNZ file1, Text::CStringNZ file2);
		static IntOS FileNameCompareW(UnsafeArray<const WChar> file1, UnsafeArray<const WChar> file2);
		static UnsafeArray<UTF8Char> GetFileDirectory(UnsafeArray<UTF8Char> buff, Text::CStringZ fileName);
		static UnsafeArray<WChar> GetFileDirectoryW(UnsafeArray<WChar> buff, UnsafeArray<const WChar> fileName);
		static UnsafeArrayOpt<UTF8Char> GetProcessFileName(UnsafeArray<UTF8Char> buff);
		static UnsafeArrayOpt<WChar> GetProcessFileNameW(UnsafeArray<WChar> buff);
		static Bool GetProcessFileName(NN<Text::StringBuilderUTF8> sb);
		static UnsafeArray<UTF8Char> ReplaceExt(UnsafeArray<UTF8Char> fileName, Text::CStringNZ ext);
		static UnsafeArray<WChar> ReplaceExtW(UnsafeArray<WChar> fileName, UnsafeArray<const WChar> ext);
		static UnsafeArray<UTF8Char> GetFileExt(UnsafeArray<UTF8Char> fileBuff, Text::CStringNZ path);
		static UnsafeArray<WChar> GetFileExtW(UnsafeArray<WChar> fileBuff, UnsafeArray<const WChar> path);
		static UnsafeArray<UTF8Char> AppendPath(UnsafeArray<UTF8Char> path, UnsafeArray<UTF8Char> pathEnd, Text::CStringNZ toAppend);
		static UnsafeArray<WChar> AppendPathW(UnsafeArray<WChar> path, UnsafeArray<const WChar> toAppend);
		static Bool AppendPath(NN<Text::StringBuilderUTF8> sb, Text::CStringNZ toAppend);
		static Optional<FindFileSession> FindFile(Text::CStringNZ path);
		static Optional<FindFileSession> FindFileW(UnsafeArray<const WChar> path);
		static UnsafeArrayOpt<UTF8Char> FindNextFile(UnsafeArray<UTF8Char> buff, NN<FindFileSession> session, OptOut<Data::Timestamp> modTime, OptOut<IO::Path::PathType> pt, OptOut<UInt64> fileSize);
		static UnsafeArrayOpt<WChar> FindNextFileW(UnsafeArray<WChar> buff, NN<FindFileSession> session, OptOut<Data::Timestamp> modTime, OptOut<IO::Path::PathType> pt, OptOut<UInt64> fileSize);
		static void FindFileClose(NN<FindFileSession> session);
		static PathType GetPathType(Text::CStringZ path);
		static PathType GetPathTypeW(UnsafeArray<const WChar> path);
		static Bool IsSymlink(Text::CStringZ path);
		static Bool PathExists(Text::CStringZ path);
		static Bool PathExistsW(UnsafeArray<const WChar> path);
		// On desktop Windows, buff must fit the absolute path; failure produces an empty string.
		static UnsafeArray<WChar> GetFullPathW(UnsafeArray<WChar> buff, UnsafeArray<const WChar> path);
	private:
		static Bool FileNameMatch(Text::CStringZ fileName, Text::CStringZ searchPattern);
	public:
		static Bool FilePathMatch(Text::CStringZ path, Text::CStringZ searchPattern);
		static Bool FilePathMatchW(UnsafeArray<const WChar> path, UnsafeArray<const WChar> searchPattern);
		static UInt64 GetFileSize(Text::CStringZ path);
		static UInt64 GetFileSizeW(UnsafeArray<const WChar> path);
		static UnsafeArrayOpt<WChar> GetSystemProgramPathW(UnsafeArray<WChar> buff);
		static UnsafeArrayOpt<UTF8Char> GetLocAppDataPath(UnsafeArray<UTF8Char> buff);
		static UnsafeArrayOpt<WChar> GetLocAppDataPathW(UnsafeArray<WChar> buff);
		static UnsafeArrayOpt<UTF8Char> GetOSPath(UnsafeArray<UTF8Char> buff);
		static UnsafeArrayOpt<WChar> GetOSPathW(UnsafeArray<WChar> buff);
		static UnsafeArrayOpt<UTF8Char> GetUserHome(UnsafeArray<UTF8Char> buff);
		static Bool GetFileTime(Text::CStringZ path, OptOut<Data::Timestamp> modTime, OptOut<Data::Timestamp> createTime, OptOut<Data::Timestamp> accessTime);
		static Data::Timestamp GetModifyTime(Text::CStringZ path);
		static UInt32 GetFileUnixAttr(Text::CStringZ path);
		static UnsafeArrayOpt<UTF8Char> GetCurrDirectory(UnsafeArray<UTF8Char> buff);
		static UnsafeArrayOpt<WChar> GetCurrDirectoryW(UnsafeArray<WChar> buff);
		static Bool SetCurrDirectory(Text::CStringZ path);
		static Bool SetCurrDirectoryW(UnsafeArray<const WChar> path);
		static Bool IsSearchPattern(Text::CStringNZ path);
		static UnsafeArray<UTF8Char> GetRealPath(UnsafeArray<UTF8Char> sbuff, Text::CStringNZ path);
	};
}
#endif
