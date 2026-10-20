#ifndef _WIFICONFIG_XPLAY_HTML_H_
#define _WIFICONFIG_XPLAY_HTML_H_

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
    "        <label for=\"group_id\" id=\"label_group_id\">group_id:"                       \
    "        </label>"                                                                      \
    "        <input type=\"text\" id=\"group_id\" name=\"group_id\">"                       \
    "        </br>"                                                                         \
    "        <label for=\"channel\">CH:"                                                    \
    "            <select name=\"channel\" id=\"channel\">"                                  \
    "                <option value=\"left\">left</option>"                                  \
    "                <option value=\"right\">right</option>"                                \
    "                <option value=\"stereo\">stereo</option>"                              \
    "                <option value=\"ch_5_1\">ch_5_1</option>"                              \
    "                <option value=\"ch_0\">ch_0</option>"                                  \
    "                <option value=\"ch_1\">ch_1</option>"                                  \
    "                <option value=\"ch_2\">ch_2</option>"                                  \
    "                <option value=\"ch_3\">ch_3</option>"                                  \
    "                <option value=\"ch_4\">ch_4</option>"                                  \
    "                <option value=\"ch_5\">ch_5</option>"                                  \
    "            </select>"                                                                 \
    "        </label>"                                                                      \
    "        </br>"                                                                         \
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
    "<script>"                                                                              \
    "    function updateOptions() {"                                                        \
    "        var conn_type = document.getElementById(\"conn_type\").value;"                 \
    "        var label_ssid = document.getElementById(\"label_ssid\");"                     \
    "        var label_pwd = document.getElementById(\"label_pwd\");"                       \
    "        var ssid = document.getElementById(\"ssid\");"                                 \
    "        var pwd = document.getElementById(\"pwd\");"                                   \
    "        if (conn_type === \"ap\") {"                                                   \
    "            label_pwd.style.display = 'block';"                                        \
    "            label_ssid.innerText = \"SSID\";"                                          \
    "            ssid.value = \"\";"                                                        \
    "            pwd.value = \"\";"                                                         \
    "        } else if (conn_type === \"p2p\") {"                                           \
    "            label_pwd.style.display = 'none';"                                         \
    "            label_ssid.innerText = \"P2P_ID\";"                                        \
    "            ssid.value = \"\";"                                                        \
    "            pwd.value = \"12341234\";"                                                 \
    "        }"                                                                             \
    "    }"                                                                                 \
    "    function submitForm() {"                                                           \
    "        var conn_type = document.getElementById(\"conn_type\").value;"                 \
    "        var user_input_ssid = document.getElementById(\"ssid\").value;"                \
    "        if (conn_type === \"p2p\") {"                                                  \
    "            document.getElementById(\"ssid\").value = \"DIRECT-\" + user_input_ssid;"  \
    "        }"                                                                             \
    "        document.querySelector(\"form\").submit();"                                    \
    "    }"                                                                                 \
    "    function setDefaultGroupId() {"                                                    \
    "        document.getElementById(\"group_id\").value = \"%d\";"                         \
    "    }"                                                                                 \
    "    function setDefaultChannel() {"                                                    \
    "        var options = document.getElementById(\"channel\").options;"                   \
    "        for (var i = 0; i < options.length; i++) {"                                    \
    "            if (options[i].value == \"%s\") {"                                         \
    "                options[i].selected = true;"                                           \
    "            }"                                                                         \
    "        }"                                                                             \
    "    }"                                                                                 \
    "    function setDefaultConnType() {"                                                   \
    "        var options = document.getElementById(\"conn_type\").options;"                 \
    "        for (var i = 0; i < options.length; i++) {"                                    \
    "            if (options[i].value == \"%s\") {"                                         \
    "                options[i].selected = true;"                                           \
    "            }"                                                                         \
    "        }"                                                                             \
    "    }"                                                                                 \
    "    function setDefaultSsid() {"                                                       \
    "        document.getElementById(\"ssid\").value = \"%s\";"                             \
    "    }"                                                                                 \
    "    function setDefaultPwd() {"                                                        \
    "        document.getElementById(\"pwd\").value = \"%s\";"                              \
    "    }"                                                                                 \
    "    window.onload = function () {"                                                     \
    "        setDefaultGroupId();"                                                          \
    "        setDefaultChannel();"                                                          \
    "        setDefaultConnType();"                                                         \
    "        updateOptions();"                                                              \
    "        setDefaultSsid();"                                                             \
    "        setDefaultPwd();"                                                              \
    "        initUi();"                                                                     \
    "    }"                                                                                 \
    "</script>"                                                                             \
    ""                                                                                      \
    "</html>"

#endif  // _WIFICONFIG_XPLAY_HTML_H_