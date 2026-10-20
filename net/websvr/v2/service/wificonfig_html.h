#ifndef _WIFICONFIG_HTML_H_
#define _WIFICONFIG_HTML_H_

#define HTTP_CMD_HTML                                                                       \
    "<!DOCTYPE html>"                                                                       \
    "<html lang=\"en\">"                                                                    \
    ""                                                                                      \
    "<head>"                                                                                \
    "    <meta charset=\"UTF-8\">"                                                          \
    "    <meta http-equiv=\"X-UA-Compatible\" content=\"IE=edge\">"                         \
    "    <meta name=\"viewport\" content=\"width=device-width, initial-scale=1.0\">"        \
    "    <title>Document</title>"                                                           \
    "</head>"                                                                               \
    ""                                                                                      \
    "<body>"                                                                                \
    "    <form action=\"form_post\" method=\"post\">"                                       \
    "        <label for=\"conn_type\">MODE:"                                                \
    "            <select name=\"conn_type\" id=\"conn_type\" onchange=\"updateOptions()\">" \
    "                <option value=\"ap\">ap</option>"                                      \
    "                <option value=\"p2p\">p2p</option>"                                    \
    "            </select>"                                                                 \
    "        </label>"                                                                      \
    "        </br>"                                                                         \
    "        <label for=\"ssid\" id=\"label_ssid\">SSID:"                                   \
    "        </label>"                                                                      \
    "        <input type=\"text\" id=\"ssid\" name=\"ssid\">"                               \
    "        </br>"                                                                         \
    "        <label for=\"pwd\" id=\"label_pwd\">PASS:"                                     \
    "            <input type=\"text\" id=\"pwd\" name=\"pwd\">"                             \
    "        </label>"                                                                      \
    "        </br>"                                                                         \
    "        </br>"                                                                         \
    "        <input type=\"submit\" value=\"SUBMIT\" onclick=\"submitForm()\">"             \
    "    </form>"                                                                           \
    "</body>"                                                                               \
    ""                                                                                      \
    "</html>"

#endif  // _WIFICONFIG_HTML_H_