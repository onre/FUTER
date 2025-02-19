#include "flucky-luke.h"
#include "futer/futer.h"

int main(int argc, char **argv) {
    futer_window_config *conf;
    futer_window *mywin;

    conf = calloc(1, sizeof(futer_window_config));
    if (!conf)
	NOPE("calloc");
    
    conf->position.x = 0;
    conf->position.y = 0;

    conf->size.width = 256;
    conf->size.height = 256;
    
    futer_init();
    mywin = futer_window_create(conf);
    futer_window_set_title(mywin, "kissat koiria");
}
