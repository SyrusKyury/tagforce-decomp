#include "libconv_machine.h"
#include "screens.h"

void cm_state_result(void);
void cm_state_ask(void);
unsigned int *cm_draw_name(unsigned int *list, int x, int y);

static unsigned int list[64];

static int ask(int state, int x, int y, int button)
{
    cm.state = state;
    cm.step = 1;
    cm.typing = 0;
    point(x, y);
    host_pointer_post_button(button, 1);
    host_pointer_post_button(button, 0);
    frame();
    cm_state_ask();
    return cm.state * 100 + cm.step;
}

static int result(int x, int y)
{
    cm.state = 4;
    cm.step = 2;
    cm.detail = 0;
    cm_draw_name(list, 200, 230);
    point(x, y);
    click();
    frame();
    cm_state_result();
    return cm.step;
}

void machine_screens(void)
{
    int yes, no, i;

    test_case("conversion machine");
    cm.result = 5;
    cm.name_w = 120;
    cm.name_size = 18;
    EQUAL(result(250, 240), 10);                    /* the name opens the details */
    EQUAL(result(100, 100), 3);                    /* anywhere else goes on */
    for (i = 6; i <= 7; i++) {
        EQUAL(ask(i, 10, 200, HOST_POINTER_LEFT), i * 100 + 1);
        yes = ask(i, 100, 40, HOST_POINTER_LEFT);
        no = ask(i, 100, 40, HOST_POINTER_RIGHT);
        CHECK(yes != i * 100 + 1 && no != i * 100 + 1 && yes != no);
    }
}
