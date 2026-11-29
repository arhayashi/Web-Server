/*
 * This file contains
 */

#include <stdio.h>
#include <string.h>

#include "constants.h"
#include "req.h"

#define BOUNDARY_MAX_LEN 70
#define BOUNDARY_BUF_LEN (BOUNDARY_MAX_LEN + 1)
#define FILENAME_MAX_LEN 127
#define FILENAME_BUF_LEN (FILENAME_MAX_LEN + 1)
#define MIME_MAX_LEN 127
#define MIME_BUF_LEN (MIME_MAX_LEN + 1)
#define CRLF_SIZE strlen("\r\n\r\n")

/*
 * This function gets the request's form data boundary and content length
 * headers and places them in boundary_buf and content_len, respectively. If
 * successful, it returns SERVER_SUCC. Otherwise, it returns SERVER_ERR.
 */

int get_req_headers(char *request, char *boundary_buf, size_t *content_len) {
    char *pos = request;

    /* get form data boundary */

    pos = strstr(pos, "boundary=");

    if (pos == NULL) {
        fprintf(stderr, "[ERROR] unable to parse form data boundary\n");
        return SERVER_ERR;
    }

    char *boundary_format = "boundary=%" STR(BOUNDARY_MAX_LEN) "[^\r\n]";

    if (sscanf(pos, boundary_format, boundary_buf) != 1) {
        fprintf(stderr, "[ERROR] unable to parse form data boundary\n");
        return SERVER_ERR;
    }

    boundary_buf[BOUNDARY_MAX_LEN] = '\0';

    /* get content length */

    pos = request;

    pos = strstr(pos, "Content-Length:");

    if (pos == NULL) {
        fprintf(stderr, "[ERROR] unable to parse data content length\n");
        return SERVER_ERR;
    }

    if (sscanf(pos, "Content-Length: %zu\n", content_len) != 1) {
        fprintf(stderr, "[ERROR] unable to parse data content length\n");
        return SERVER_ERR;
    }

    return SERVER_SUCC;
} /* get_req_headers() */

/*
 * This function gets the headers between each boundary for form data POST
 * requests. It gets the filename, placing it in filename_buf and the
 * mime type, placing it in mime_buf. If the mime type is not defined,
 * mime_buf is set to application/octet-stream by default. This function
 * returns SERVER_ERR on error and SERVER_SUCC on success.
 */

int get_form_headers(char *request, char *filename_buf, char *mime_buf) {
    char *pos;

    /* get filename */

    pos = strstr(request, "filename=");

    if (pos == NULL) {
        fprintf(stderr, "[ERROR] unable to parse request filename\n");
        return SERVER_ERR;
    }

    char *filename_format = "filename=\"%" STR(FILENAME_MAX_LEN) "[^\"]";

    if (sscanf(pos, filename_format, filename_buf) != 1) {
        fprintf(stderr, "[ERROR] unable to parse request filename\n");
        return SERVER_ERR;
    }

    filename_buf[FILENAME_MAX_LEN] = '\0';

    /* get mime type */

    // set to application/octet-stream if no defined type

    pos = strstr(request, "Content-Type:");

    if (pos == NULL) {
        fprintf(stderr, "[WARNING] unable to parse request content type..."
                        "using application/octet-stream\n");
    }

    if (pos != NULL) {
        char *mime_format = "Content-Type: %" STR(MIME_MAX_LEN) "s\n";

        if (sscanf(pos, mime_format, mime_buf) == 1) {
            mime_buf[MIME_MAX_LEN] = '\0';
            return SERVER_SUCC;
        }

        fprintf(stderr, "[WARNING] unable to parse request content type..."
                        "using application/octet-stream\n");
    }

    strncpy(mime_buf, "application/octet-stream", MIME_MAX_LEN);
    mime_buf[MIME_MAX_LEN] = '\0';

    return SERVER_SUCC;
} /* get_form_header() */

/*
 * This function ...
 */

void handle_post_response(char *response, char *request, int req_len) {
    char boundary_buf[BOUNDARY_BUF_LEN] = { '\0' };
    char filename_buf[FILENAME_BUF_LEN] = { '\0' };
    char mime_buf[MIME_BUF_LEN] = { '\0' };

    size_t req_content_len;     // Content-Length value in request header
    size_t form_content_len;    // length of the form data itself
    size_t form_boundary_len;   // length of form data boundary
    size_t pre_form_data_len;   // number of bytes before the content start
    size_t post_form_data_len;  // number of bytes after the content end
    char *body_start;
    char *header_end;

    char *pos = request;
    int ret = 0;

    /* get form boundary and request body content length */

    ret = get_req_headers(pos, boundary_buf, &req_content_len);

    if (ret == SERVER_ERR) {
        return;
    }

    /* get form data headers */

    pos = strstr(pos, "\r\n\r\n");

    if (pos == NULL) {
        fprintf(stderr, "[ERROR] malformed request\n");
        return;
    }

    pos += CRLF_SIZE; // add so points to after main header line break

    ret = get_form_headers(pos, filename_buf, mime_buf);

    if (ret == SERVER_ERR) {
        return;
    }

    /* determine form data length */

    // add length of -- because browser adds it when separating each section

    form_boundary_len = strlen(boundary_buf) + strlen("--");

    body_start = pos;
    header_end = strstr(pos, "\r\n\r\n");

    if (header_end == NULL) {
        fprintf(stderr, "[ERROR] malformed request\n");
        return;
    }

    header_end += CRLF_SIZE; // add so points to start of form content

    // would be negative so would overflow; indicates something went wrong

    if (body_start > header_end) {
        fprintf(stderr, "[ERROR] malformed request\n");
        return;
    }

    pre_form_data_len = header_end - body_start;
    post_form_data_len = (CRLF_SIZE) +
                         (form_boundary_len + strlen("--"));

    form_content_len = (req_content_len) -
                       (pre_form_data_len + post_form_data_len);

    printf("message: %.*s\n", (int)form_content_len, header_end);

} /* handle_post_response() */

