#ifndef _SM_IO_FILEANALYSE_SBFRAMEDETAIL
#define _SM_IO_FILEANALYSE_SBFRAMEDETAIL
#include "IO/FileAnalyse/FrameDetailHandler.h"
#include "Text/StringBuilderUTF8.h"

namespace IO
{
	namespace FileAnalyse
	{
		class SBFrameDetail : public IO::FileAnalyse::FrameDetailHandler
		{
		private:
			NN<Text::StringBuilderUTF8> sb;
		public:
			SBFrameDetail(NN<Text::StringBuilderUTF8> sb);
			virtual ~SBFrameDetail();

			virtual void AddHeader(Text::CStringNZ header);
			virtual void AddField(UInt64 ofst, UInt64 size, Text::CStringNZ name, Text::CStringOptNZ value);
			virtual void AddSubfield(UInt64 ofst, UInt64 size, Text::CStringNZ name, Text::CStringOptNZ value);
			virtual void AddFieldSeperstor(UInt64 ofst, Text::CStringNZ name);
			virtual void AddText(UInt64 ofst, Text::CStringNZ name);
			virtual void AddSubframe(UInt64 ofst, UInt64 size);
		};
	}
}
#endif
