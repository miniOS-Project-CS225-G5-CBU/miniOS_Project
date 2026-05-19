#include "file_log.h"
#include <unistd.h>
#include <stdlib.h>
#include <stdio.h>

/* Shutdown animation - displays loading bar then exits */
void dbzSpinnerLoading() {
    const char *charging[] = {
        "[            ]",  "[=           ]", "[==          ]", "[===         ]",
        "[====        ]",  "[=====       ]", "[======      ]", "[=======     ]",
        "[========    ]",  "[=========   ]", "[==========  ]", "[=========== ]",
        "[============💥]",
    };
    const int frames = sizeof(charging) / sizeof(charging[0]);

    printf(RED "Shutting down...\n" RST);

    /* Loop through animation frames */
    for (int i = 0; i < frames; i++) {
        printf("\r" Y "%s" RST, charging[i]);
        fflush(stdout);
        usleep(111337);  /* Delay for animation effect */
    }
    
    log_event("System shutdown by the user");
    exit(EXIT_SUCCESS);
}