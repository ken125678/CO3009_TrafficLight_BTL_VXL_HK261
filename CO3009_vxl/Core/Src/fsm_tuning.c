#include "fsm_tuning.h"
#include "global.h"
#include "software_timer.h"
#include "button.h"
#include "traffic_light.h"

/* Both modules visibly identify the duration being edited. */
static void show_tuning_colour(void)
{
    LightColor_t colour;

    switch (status)
    {
        case TUNE_RED:
            colour = LIGHT_RED;
            break;
        case TUNE_GREEN:
            colour = LIGHT_GREEN;
            break;
        case TUNE_AMBER:
            colour = LIGHT_AMBER;
            break;
        default:
            return;
    }

    traffic_set(ROAD_1, colour);
    traffic_set(ROAD_2, colour);
}

/* Keep the physically required relationship RED = GREEN + AMBER true while
 * editing.  RED edits adjust GREEN; GREEN/AMBER edits adjust RED. */
static void adjust_tuning_duration(int direction)
{
    if (status == TUNE_RED)
    {
        if (direction > 0 && temp_red < 99)
        {
            ++temp_red;
            ++temp_green;
        }
        else if (direction < 0 && temp_green > 1)
        {
            --temp_red;
            --temp_green;
        }
    }
    else if (status == TUNE_GREEN)
    {
        if (direction > 0 && temp_red < 99)
        {
            ++temp_green;
            ++temp_red;
        }
        else if (direction < 0 && temp_green > 1)
        {
            --temp_green;
            --temp_red;
        }
    }
    else if (status == TUNE_AMBER)
    {
        if (direction > 0 && temp_red < 99)
        {
            ++temp_amber;
            ++temp_red;
        }
        else if (direction < 0 && temp_amber > 1)
        {
            --temp_amber;
            --temp_red;
        }
    }
}

static void enter_auto_from_tuning(void)
{
    clearTimer(TIMER_BLINK);
    /* Set the previously green direction RED before opening road 2. */
    traffic_set(ROAD_1, LIGHT_RED);
    traffic_set(ROAD_2, LIGHT_GREEN);
    count_road1 = time_red;
    count_road2 = time_green;
    setTimer(TIMER_PHASE, time_green * 1000);
    setTimer(TIMER_1SEC, 1000);
    status = AUTO_RED1_GREEN2;
    clearAllButtonFlags();
}

static void validate_and_commit_durations(void)
{
    if (temp_red == temp_green + temp_amber &&
        temp_red >= 2 && temp_red <= 99 &&
        temp_green >= 1 && temp_amber >= 1)
    {
        time_red = temp_red;
        time_green = temp_green;
        time_amber = temp_amber;
    }
    else
    {
        int g = temp_green < 1 ? 1 : (temp_green > 98 ? 98 : temp_green);
        int a = temp_amber < 1 ? 1 : (temp_amber > 98 ? 98 : temp_amber);
        if (g + a > 99) g = 99 - a;
        time_green = g;
        time_amber = a;
        time_red = g + a;
    }
}

void fsm_tuning_run(void)
{
    if (status != TUNE_RED && status != TUNE_GREEN && status != TUNE_AMBER)
        return;

    show_tuning_colour();

    if (timer_flag[TIMER_BLINK])
    {
        /* Main's tuning_led_task() owns the 2-Hz status LED. */
        clearTimer(TIMER_BLINK);
    }

    if (isButtonPressed(BTN_CONFIRM))
    {
        validate_and_commit_durations();
        enter_auto_from_tuning();
        return;
    }
    if (isButtonPressed(BTN_MODE))
    {
        if (status == TUNE_RED) status = TUNE_GREEN;
        else if (status == TUNE_GREEN) status = TUNE_AMBER;
        else
        {
            enter_auto_from_tuning();
            return;
        }
        show_tuning_colour();
        clearAllButtonFlags();
        return;
    }
    if (isButtonPressed(BTN_USER_IDX))
    {
        temp_red = 5;
        temp_green = 3;
        temp_amber = 2;
        clearAllButtonFlags();
        return;
    }
    if (isButtonPressed(BTN_INC_SWITCH) || isButtonLongPressed(BTN_INC_SWITCH))
    {
        adjust_tuning_duration(1);
    }
    if (isButtonPressed(BTN_DEC) || isButtonLongPressed(BTN_DEC))
    {
        adjust_tuning_duration(-1);
    }
}
