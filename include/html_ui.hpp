
#pragma once

#include <iostream>
#include <fstream>
#include <string>
#include <vector>
#include <algorithm>

#include "network.hpp"

inline std::string html_escape(const std::string& str)
{
    std::string result;
    result.reserve(str.size());

    for (char c : str)
    {
        switch (c)
        {
            case '&':  result += "&amp;";  break;
            case '<':  result += "&lt;";   break;
            case '>':  result += "&gt;";   break;
            case '"':  result += "&quot;"; break;
            case '\'': result += "&#39;";  break;
            default:   result += c;        break;
        }
    }

    return result;
}

inline bool export_html(
    const RequestResponse& exchanges,
    const std::string& filename = "benchmark.html"
)
{
    std::ofstream file(filename);

    if (!file.is_open())
        return false;

    const size_t count = std::max(
        exchanges.request.size(),
        exchanges.response.size()
    );

    file << R"(
<!DOCTYPE html>
<html lang="en">
<head>
<meta charset="UTF-8">
<meta name="viewport" content="width=device-width, initial-scale=1.0">

<title>MMA Client - Exchanges</title>

<style>
    * {
        box-sizing: border-box;
    }

    body {
        margin: 0;
        padding: 40px;
        background: #111318;
        color: #e5e7eb;
        font-family: system-ui, sans-serif;
    }

    .container {
        max-width: 1200px;
        margin: auto;
    }

    h1 {
        font-size: 26px;
        font-weight: 600;
        margin-bottom: 5px;
    }

    .subtitle {
        color: #858b98;
        margin-bottom: 30px;
        font-size: 14px;
    }

    .exchange {
        background: #191c23;
        border: 1px solid #292e38;
        border-radius: 12px;
        padding: 20px;
        margin-bottom: 18px;
    }

    .exchange-header {
        display: flex;
        justify-content: space-between;
        align-items: center;
        font-size: 14px;
        color: #9299a8;
        margin-bottom: 16px;
    }

    .columns {
        display: grid;
        grid-template-columns: 1fr 1fr;
        gap: 16px;
    }

    .column-title {
        font-size: 12px;
        text-transform: uppercase;
        letter-spacing: 1px;
        color: #9299a8;
        margin-bottom: 10px;
    }

    .request .column-title {
        color: #79a9ff;
    }

    .response .column-title {
        color: #7dd9a5;
    }

    .message {
        background: #111318;
        border: 1px solid #292e38;
        border-radius: 7px;
        padding: 12px;
        margin: 0 0 8px;

        white-space: pre-wrap;
        overflow-wrap: anywhere;

        font-family: monospace;
        font-size: 13px;
        line-height: 1.5;

        color: #d6d9e0;
    }

    .empty {
        color: #626977;
        font-style: italic;
        font-size: 13px;
    }

    .stats {
        display: flex;
        gap: 12px;
        flex-wrap: wrap;
        margin-bottom: 25px;
    }

    .stat {
        background: #191c23;
        border: 1px solid #292e38;
        border-radius: 9px;
        padding: 12px 16px;
        min-width: 130px;
    }

    .stat-label {
        color: #858b98;
        font-size: 12px;
    }

    .stat-value {
        font-size: 21px;
        font-weight: 600;
        margin-top: 4px;
    }

    .request-count {
        color: #79a9ff;
    }

    .response-count {
        color: #7dd9a5;
    }

    @media (max-width: 700px) {
        body {
            padding: 18px;
        }

        .columns {
            grid-template-columns: 1fr;
        }
    }
</style>
</head>

<body>
<div class="container">
)";

    file << "<h1>MMA Client</h1>\n";

    file << "<div class=\"subtitle\">"
         << "Request / Response history"
         << "</div>\n";

    file << "<div class=\"stats\">\n";

    file << "<div class=\"stat\">"
         << "<div class=\"stat-label\">Total exchanges</div>"
         << "<div class=\"stat-value\">" << count << "</div>"
         << "</div>\n";

    file << "<div class=\"stat\">"
         << "<div class=\"stat-label\">Requests</div>"
         << "<div class=\"stat-value request-count\">"
         << exchanges.request.size()
         << "</div></div>\n";

    file << "<div class=\"stat\">"
         << "<div class=\"stat-label\">Responses</div>"
         << "<div class=\"stat-value response-count\">"
         << exchanges.response.size()
         << "</div></div>\n";

    file << "</div>\n";

    for (size_t req_id = 0; req_id < count; ++req_id)
    {
        const bool has_request =
            req_id < exchanges.request.size();

        const bool has_response =
            req_id < exchanges.response.size();

        file << "<section class=\"exchange\">\n";

        file << "<div class=\"exchange-header\">"
             << "<span>Request ID: #" << req_id << "</span>"
             << "</div>\n";

        file << "<div class=\"columns\">\n";

        // Request
        file << "<div class=\"request\">\n";
        file << "<div class=\"column-title\">Request</div>\n";

        if (has_request)
        {
            file << "<pre class=\"message\">"
                 << html_escape(exchanges.request[req_id])
                 << "</pre>\n";
        }
        else
        {
            file << "<div class=\"empty\">No request</div>\n";
        }

        file << "</div>\n";

        // Response
        file << "<div class=\"response\">\n";
        file << "<div class=\"column-title\">Response</div>\n";

        if (has_response)
        {
            file << "<pre class=\"message\">"
                 << html_escape(exchanges.response[req_id])
                 << "</pre>\n";
        }
        else
        {
            file << "<div class=\"empty\">No response</div>\n";
        }

        file << "</div>\n";

        file << "</div>\n";
        file << "</section>\n";
    }

    file << R"(
</div>
</body>
</html>
)";

    return file.good();
}

