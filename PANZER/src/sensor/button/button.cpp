#include "button.h"

bool getBtnState()
{
    return digitalRead(BUT);
}