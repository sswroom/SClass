#ifndef _SM_SSWR_AVIREAD_AVIRGGUFFORM
#define _SM_SSWR_AVIREAD_AVIRGGUFFORM
#include "AI/GGUFModel.h"
#include "SSWR/AVIRead/AVIRCore.h"
#include "UI/GUIForm.h"

namespace SSWR
{
	namespace AVIRead
	{
		class AVIRGGUFForm : public UI::GUIForm
		{
		private:
			NN<SSWR::AVIRead::AVIRCore> core;
			NN<AI::GGUFModel> model;
		public:
			AVIRGGUFForm(Optional<UI::GUIClientControl> parent, NN<UI::GUICore> ui, NN<SSWR::AVIRead::AVIRCore> core, NN<AI::GGUFModel> model);
			virtual ~AVIRGGUFForm();
			virtual void OnMonitorChanged();
		};
	}
}
#endif
