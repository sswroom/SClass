#include "Stdafx.h"
#include "IO/DirectoryPackage.h"
#include "IO/FileParser.h"
#include "IO/Path.h"
#include "IO/StmData/FileData.h"
#include "Text/MyString.h"

#define HDRSIZE 512

Optional<IO::ParsedObject> IO::FileParser::ParseFile(NN<IO::StreamData> fd, Optional<IO::PackageFile> pkgFile, IO::ParserType targetType)
{
	UInt8 hdr[HDRSIZE];
	fd->GetRealData(0, HDRSIZE, BYTEARR(hdr));
	return ParseFileHdr(fd, pkgFile, targetType, BYTEARR(hdr));
}

Optional<IO::ParsedObject> IO::FileParser::ParseFilePath(Text::CStringNZ filePath)
{
	Optional<IO::PackageFile> pkg = nullptr;
	UIntOS i = filePath.LastIndexOf(IO::Path::PATH_SEPERATOR);
	if (i != INVALID_INDEX)
	{
		NN<Text::String> dir = Text::String::New(filePath.Substring(0, i));
		NEW_CLASSOPT(pkg, IO::DirectoryPackage(dir));
		dir->Release();
	}
	Optional<IO::ParsedObject> pobj;
	{
		IO::StmData::FileData fd(filePath, false);	
		pobj = this->ParseFile(fd, pkg, IO::ParserType::Unknown);
	}
	pkg.Delete();
	return pobj;
}

const UIntOS IO::FileParser::hdrSize = HDRSIZE;
