#include "HitUI.h"

std::unique_ptr<HitUI> HitUI::instance_ = nullptr;

HitUI* HitUI::GetInstance()
{
    if (!instance_) {

        instance_ = std::make_unique<HitUI>(ConstructorKey());
    }
    return instance_.get();
}

void HitUI::SetUp(int number)
{
}

void HitUI::Draw()
{
}
