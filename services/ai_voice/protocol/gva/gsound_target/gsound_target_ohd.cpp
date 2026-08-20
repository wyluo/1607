
extern "C" {

#include "gsound_target_ohd.h"
#include "gsound_custom_actions.h"

static const GSoundOhdInterface *ohd_interface = NULL;

GSoundStatus GSoundTargetGetOhdState(GSoundOhdState *ohd_status_out)
{
    *ohd_status_out = gsound_custom_get_ohd_state();
    return GSOUND_STATUS_OK;
}

GSoundStatus GSoundTargetOhdInit(const GSoundOhdInterface *handlers) {
    ohd_interface = handlers;
    return GSOUND_STATUS_OK;
}

void GSoundTargetUpdateOhdState(GSoundOhdState ohd_status)
{
    if (ohd_interface) {
        ohd_interface->gsound_ohd_status(ohd_status);
    }
}

}
