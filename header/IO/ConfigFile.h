#ifndef _SM_IO_CONFIGFILE
#define _SM_IO_CONFIGFILE
#include "Data/ArrayListStringNN.h"
#include "Data/FastStringMapNN.hpp"
#include "IO/ParsedObject.h"

namespace IO
{
	class ConfigFile : public IO::ParsedObject
	{
	protected:
		NN<Text::String> defCate;
	private:
		Data::FastStringMapNN<Data::FastStringMapNN<Text::String>> cfgVals;

		void MergeCate(NN<Data::FastStringMapNN<Text::String>> myCate, NN<Data::FastStringMapNN<Text::String>> cateToMerge);
	public:
		ConfigFile(NN<Text::String> sourceName);
		ConfigFile(Text::CStringNZ sourceName);
		virtual ~ConfigFile();

		virtual IO::ParserType GetParserType() const;
		Optional<Text::String> GetValue(NN<Text::String> name);
		Optional<Text::String> GetValue(Text::CStringNZ name);
		virtual Optional<Text::String> GetCateValue(NN<Text::String> category, NN<Text::String> name);
		virtual Optional<Text::String> GetCateValue(Text::CStringNZ category, Text::CStringNZ name);
		virtual Bool SetValue(NN<Text::String> category, NN<Text::String> name, Optional<Text::String> value);
		virtual Bool SetValue(Text::CStringNZ category, Text::CStringNZ name, Text::CString value);
		virtual Bool RemoveValue(Text::CStringOptNZ category, Text::CStringNZ name);
		virtual UIntOS GetCateCount() const;
		virtual UIntOS GetCateList(NN<Data::ArrayListStringNN> cateList, Bool withEmpty);
		virtual UIntOS GetKeys(NN<Text::String> category, NN<Data::ArrayListStringNN> keyList);
		virtual UIntOS GetKeys(Text::CStringNZ category, NN<Data::ArrayListStringNN> keyList);
		virtual UIntOS GetCount(Text::CStringOptNZ category) const;
		virtual Optional<Text::String> GetKey(Text::CStringOptNZ category, UIntOS index) const;
		virtual Bool HasCategory(Text::CStringOptNZ category) const;
		Optional<IO::ConfigFile> CloneCate(Text::CStringOptNZ category);

		void MergeConfig(NN<IO::ConfigFile> cfg);
	};
}
#endif
