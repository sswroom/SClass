#ifndef _SM_TEXT_MIMEOBJECT
#define _SM_TEXT_MIMEOBJECT
#include "IO/StreamData.h"
#include "IO/ParsedObject.h"
#include "IO/Stream.h"
#include "Text/CString.h"

namespace Text
{
	class MIMEObject : public IO::ParsedObject
	{
	protected:
		MIMEObject(Text::CStringNZ sourceName);
	public:
		virtual ~MIMEObject();

		virtual Text::CStringZ GetClassName() const = 0;
		virtual Text::CStringZ GetContentType() const = 0;
		virtual UIntOS WriteStream(NN<IO::Stream> stm) const = 0;
		virtual NN<MIMEObject> Clone() const = 0;

		virtual IO::ParserType GetParserType() const;

		static Optional<Text::MIMEObject> ParseFromData(NN<IO::StreamData> data, Text::CStringNZ contentType);
		static Optional<Text::MIMEObject> ParseFromFile(Text::CStringNZ fileName);
	};
}
#endif
