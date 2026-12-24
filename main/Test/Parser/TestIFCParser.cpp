#include "Stdafx.h"
#include "Core/Core.h"
#include "IO/StmData/MemoryDataRef.h"
#include "Parser/FileParser/IFCParser.h"

static Bool TestSlices()
{
	const UTF8Char reference[] = {'#', '1', '2', '3'};
	Text::CStringOptNZ ref = Text::CStringNZ(reference, 3);
	if (Parser::FileParser::IFCParser::Ref(ref) != 12) return false;
	if (Parser::FileParser::IFCParser::Ref(nullptr) != 0) return false;

	const UTF8Char refsText[] = {'#', '1', '2', ',', '#', '4', '5'};
	Data::ArrayListNative<UInt32> refs = Parser::FileParser::IFCParser::Refs(Text::CStringNZ(refsText, 6));
	if (refs.GetCount() != 2 || refs.GetItem(0) != 12 || refs.GetItem(1) != 4) return false;

	const UTF8Char numberText[] = {'1', '2', '3'};
	Data::ArrayListNative<Double> numbers = Parser::FileParser::IFCParser::Numbers(Text::CStringNZ(numberText, 2));
	if (numbers.GetCount() != 1 || numbers.GetItem(0) != 12) return false;
	numbers = Parser::FileParser::IFCParser::Numbers(CSTR("(-2.5,+3e2,.75)"));
	if (numbers.GetCount() != 3 || numbers.GetItem(0) != -2.5 || numbers.GetItem(1) != 300 || Math_Abs(numbers.GetItem(2) - 0.75) > 1e-12) return false;

	const UTF8Char arguments[] = {'1', ',', '\'', 'a', ',', 'b', '\'', ',', '(', '2', ',', '3', ')', '9'};
	Data::ArrayListObj<Text::CStringOptNZ> args;
	Parser::FileParser::IFCParser::SplitArgs(args, Text::CStringNZ(arguments, sizeof(arguments) - 1));
	return args.GetCount() == 3 && args.GetItem(0).OrEmpty().Equals(CSTR("1")) &&
		args.GetItem(1).OrEmpty().Equals(CSTR("'a,b'")) &&
		args.GetItem(2).OrEmpty().Equals(CSTR("(2,3)"));
}

static Bool TestModel()
{
	static const UTF8Char data[] =
		"ISO-10303-21;\n"
		"#1=IFCCARTESIANPOINTLIST3D (((0.,0.,0.),(2.,0.,0.),(0.,3.,0.)));\n"
		"#2=IFCTRIANGULATEDFACESET(#1,$,$,((1,2,3)));\n"
		"#3=IFCSHAPEREPRESENTATION($,$,$,(#2));\n"
		"#4=IFCPRODUCTDEFINITIONSHAPE($,$,(#3));\n"
		"#5=IFCWALL($,$,$,$,$,$,#4);";
	IO::StmData::MemoryDataRef fd(data, sizeof(data) - 1);
	fd.SetFullName(CSTR("test.ifc"));
	Parser::FileParser::IFCParser parser;
	NN<IO::ParsedObject> parsed;
	if (!parser.ParseFileHdr(fd, nullptr, IO::ParserType::Model3D, Data::ByteArrayR(data, sizeof(data) - 1)).SetTo(parsed)) return false;
	NN<Math::Model3D> model = NN<Math::Model3D>::ConvertFrom(parsed);
	Math::Vector3D minPt, maxPt;
	model->GetBounds(minPt, maxPt);
	Bool ok = model->GetCount() == 1 && minPt == Math::Vector3D(0, 0, 0) && maxPt == Math::Vector3D(2, 3, 0);
	model.Delete();
	return ok;
}

static Bool TestExtrusion()
{
	static const UTF8Char data[] =
		"ISO-10303-21;\n"
		"#1=IFCRECTANGLEPROFILEDEF(.AREA.,$,$,4.,2.);\n"
		"#2=IFCEXTRUDEDAREASOLID(#1,$,$,3.);\n"
		"#3=IFCSHAPEREPRESENTATION($,$,$,(#2));\n"
		"#4=IFCPRODUCTDEFINITIONSHAPE($,$,(#3));\n"
		"#5=IFCWALL($,$,$,$,$,$,#4);";
	IO::StmData::MemoryDataRef fd(data, sizeof(data) - 1);
	fd.SetFullName(CSTR("test.ifc"));
	Parser::FileParser::IFCParser parser;
	NN<IO::ParsedObject> parsed;
	if (!parser.ParseFileHdr(fd, nullptr, IO::ParserType::Model3D, Data::ByteArrayR(data, sizeof(data) - 1)).SetTo(parsed)) return false;
	NN<Math::Model3D> model = NN<Math::Model3D>::ConvertFrom(parsed);
	Math::Vector3D minPt, maxPt;
	model->GetBounds(minPt, maxPt);
	Bool ok = model->GetCount() == 12 && minPt == Math::Vector3D(-2, -1, 0) && maxPt == Math::Vector3D(2, 1, 3);
	model.Delete();
	return ok;
}

Int32 MyMain(NN<Core::ProgControl> progCtrl)
{
	if (!TestSlices()) return 1;
	if (!TestModel()) return 2;
	if (!TestExtrusion()) return 3;
	return 0;
}
