#ifndef _REQ_H_
#define _REQ_H_

int get_form_boundary(char *, char *);
int get_form_headers(char *, char *, char *);
void handle_post_response(char *, char *, int);

#endif
