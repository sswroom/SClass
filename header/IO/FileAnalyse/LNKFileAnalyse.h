#ifndef _SM_IO_FILEANALYSE_LNKFILEANALYSE
#define _SM_IO_FILEANALYSE_LNKFILEANALYSE
#include "Data/SyncArrayListNN.hpp"
#include "IO/StreamData.h"
#include "IO/FileAnalyse/FileAnalyser.h"
#include "Sync/Mutex.h"
#include "Sync/Thread.h"
#include "Text/CString.h"
#include "Text/StringBuilderUTF8.h"

namespace IO
{
	namespace FileAnalyse
	{
		class LNKFileAnalyse : public IO::FileAnalyse::FileAnalyser
		{
		private:
			enum class TagType
			{
				ShellLinkHeader,
				LinkTargetIDList,
				LinkInfo,
				NameString,
				RelativePath,
				WorkingDir,
				CommandLineArguments,
				IconLocation,
				ExtraData
			};

			struct TagInfo
			{
				TagType tagType;
				UInt64 ofst;
				UIntOS size;
			};
		private:
			Optional<IO::StreamData> fd;
			Data::SyncArrayListNN<TagInfo> tags;
			
			Bool pauseParsing;
			Sync::Thread thread;

			static void __stdcall ParseThread(NN<Sync::Thread> thread);
		public:
			LNKFileAnalyse(NN<IO::StreamData> fd);
			virtual ~LNKFileAnalyse();

			virtual Text::CStringZ GetFormatName();
			virtual UIntOS GetFrameCount();
			virtual Bool GetFrameName(UIntOS index, NN<Text::StringBuilderUTF8> sb);
			virtual UIntOS GetFrameIndex(UInt64 ofst);
			virtual Optional<FrameDetail> GetFrameDetail(UIntOS index);

			virtual Bool IsError();
			virtual Bool IsParsing();
			virtual Bool TrimPadding(Text::CStringNZ outputFile);

			static Text::CStringZ TagTypeGetName(TagType tagType);
			static Text::CStringZ ShowWindowGetName(UInt32 showWindow);
			static Text::CStringZ DriveTypeGetName(UInt32 driveType);
			static Text::CStringZ FontFamilyGetName(UInt32 fontFamily);
		};
	}
}
#endif
