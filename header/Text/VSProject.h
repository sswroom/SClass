#ifndef _SM_TEXT_VSPROJECT
#define _SM_TEXT_VSPROJECT
#include "Data/ArrayListNN.hpp"
#include "Text/CodeProject.h"

namespace Text
{
	class VSFile : public Text::CodeFile
	{
	private:
		NN<Text::String> fileName;
	public:
		VSFile(NN<Text::String> fileName);
		VSFile(Text::CStringNZ fileName);
		virtual ~VSFile();

		virtual NN<Text::String> GetFileName() const;
	};

	class VSProjContainer
	{
	public:
		virtual void AddChild(NN<Text::CodeObject> obj) = 0;
	};

	class VSContainer : public Text::CodeContainer, public VSProjContainer
	{
	private:
		NN<Text::String> contName;
		Data::ArrayListNN<CodeObject> childList;
	public:
		VSContainer(NN<Text::String> contName);
		VSContainer(Text::CStringNZ contName);
		virtual ~VSContainer();

		virtual void SetContainerName(Text::CStringNZ contName);
		virtual NN<Text::String> GetContainerName() const;

		virtual UIntOS GetChildCount() const;
		virtual NN<CodeObject> GetChildNoCheck(UIntOS index) const;
		virtual Optional<CodeObject> GetChildObj(UIntOS index) const;

		virtual void AddChild(NN<Text::CodeObject> obj);
	};

	class VSProject : public Text::CodeProject, public VSProjContainer 
	{
	public:
		typedef enum
		{
			VSV_UNKNOWN,
			VSV_VS6,
			VSV_VS71,
			VSV_VS8,
			VSV_VS9,
			VSV_VS10,
			VSV_VS11,
			VSV_VS12
		} VisualStudioVersion;
	private:
		VisualStudioVersion ver;
		NN<Text::String> projName;
		Data::ArrayListNN<CodeObject> childList;
	public:
		VSProject(Text::CStringNZ name, VisualStudioVersion ver);
		virtual ~VSProject();

		virtual ProjectType GetProjectType() const;
		virtual void SetProjectName(NN<Text::String> projName);
		virtual void SetProjectName(Text::CStringNZ projName);
		virtual NN<Text::String> GetContainerName() const;

		virtual UIntOS GetChildCount() const;
		virtual NN<CodeObject> GetChildNoCheck(UIntOS index) const;
		virtual Optional<CodeObject> GetChildObj(UIntOS index) const;

		virtual void AddChild(NN<Text::CodeObject> obj);
		VisualStudioVersion GetVSVersion() const;
	};
}
#endif
