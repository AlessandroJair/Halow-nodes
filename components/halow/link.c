#include "link.h"

static const char *TAG = "Link";

void link_state_change_hanndler(enum mmwlan_link_state link_state, void *arg){
    if (link_state==MMWLAN_LINK_UP){
        struct mmosal_semb *link_up_semaphore = (struct mmosal_semb *)arg;
        bool ok = mmosal_semb_give(link_up_semaphore);
        if(ok!=true){
            ESP_LOGI(TAG, "Failed to give link_up_semaphore");
            MMOSAL_ASSERT(false);
        }
    }
}