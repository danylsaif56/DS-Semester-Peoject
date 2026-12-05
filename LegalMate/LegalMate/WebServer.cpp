#include "WebServer.h"
#include "InputUtils.h"
#include "TreeComparison.h"

#include <iostream>
#include <fstream>
#include <sstream>
#include <cstdlib>

#ifdef _WIN32
    #ifndef WIN32_LEAN_AND_MEAN
        #define WIN32_LEAN_AND_MEAN
    #endif
    #ifndef NOMINMAX
        #define NOMINMAX
    #endif
    #include <winsock2.h>
    #include <ws2tcpip.h>
    #ifdef _MSC_VER
        #pragma comment(lib, "ws2_32.lib")
    #endif
    typedef SOCKET SocketHandle;
    static const SocketHandle NO_SOCKET = INVALID_SOCKET;
    static void closeSocket(SocketHandle s) { ::closesocket(s); }
    static const int SEND_FLAGS = 0;
#else
    #include <sys/types.h>
    #include <sys/socket.h>
    #include <sys/time.h>
    #include <netinet/in.h>
    #include <unistd.h>
    typedef int SocketHandle;
    static const SocketHandle NO_SOCKET = -1;
    static void closeSocket(SocketHandle s) { ::close(s); }
    #ifdef MSG_NOSIGNAL
        static const int SEND_FLAGS = MSG_NOSIGNAL;
    #else
        static const int SEND_FLAGS = 0;
    #endif
#endif

using namespace std;

static const int MAX_REQUEST_BYTES = 1000000;   // refuse anything bigger
static const int MAX_PARAMS = 24;

// ===================================================================== small helpers

struct Params
{
    string keys[MAX_PARAMS];
    string values[MAX_PARAMS];
    int count;

    Params() : count(0) {}

    void add(const string& key, const string& value)
    {
        if (count < MAX_PARAMS)
        {
            keys[count] = key;
            values[count] = value;
            count++;
        }
    }

    string get(const string& key) const
    {
        for (int i = 0; i < count; i++)
        {
            if (keys[i] == key)
            {
                return values[i];
            }
        }
        return "";
    }
};

static int hexValue(char c)
{
    if (c >= '0' && c <= '9') return c - '0';
    if (c >= 'a' && c <= 'f') return c - 'a' + 10;
    if (c >= 'A' && c <= 'F') return c - 'A' + 10;
    return -1;
}

// "a%20b+c" -> "a b c"
static string urlDecode(const string& text)
{
    string result;
    for (size_t i = 0; i < text.size(); i++)
    {
        if (text[i] == '+')
        {
            result += ' ';
        }
        else if (text[i] == '%' && i + 2 < text.size() &&
                 hexValue(text[i + 1]) >= 0 && hexValue(text[i + 2]) >= 0)
        {
            result += static_cast<char>(hexValue(text[i + 1]) * 16 + hexValue(text[i + 2]));
            i += 2;
        }
        else
        {
            result += text[i];
        }
    }
    return result;
}

// "a=1&b=two%20words" -> Params
static void parseParams(const string& text, Params& params)
{
    size_t start = 0;
    while (start <= text.size())
    {
        size_t end = text.find('&', start);
        if (end == string::npos)
        {
            end = text.size();
        }
        string pair = text.substr(start, end - start);
        if (!pair.empty())
        {
            size_t equals = pair.find('=');
            if (equals == string::npos)
            {
                params.add(urlDecode(pair), "");
            }
            else
            {
                params.add(urlDecode(pair.substr(0, equals)), urlDecode(pair.substr(equals + 1)));
            }
        }
        start = end + 1;
    }
}

static string toLower(const string& text)
{
    string result = text;
    for (size_t i = 0; i < result.size(); i++)
    {
        result[i] = static_cast<char>(tolower(static_cast<unsigned char>(result[i])));
    }
    return result;
}

// Finds "name: value" in the header text (names are compared in lowercase).
static string findHeader(const string& headerText, const string& nameLower)
{
    size_t position = 0;
    while (position < headerText.size())
    {
        size_t lineEnd = headerText.find("\r\n", position);
        if (lineEnd == string::npos)
        {
            lineEnd = headerText.size();
        }
        string line = headerText.substr(position, lineEnd - position);
        size_t colon = line.find(':');
        if (colon != string::npos && toLower(trimText(line.substr(0, colon))) == nameLower)
        {
            return trimText(line.substr(colon + 1));
        }
        position = lineEnd + 2;
    }
    return "";
}

// ===================================================================== JSON helpers

static string jsonEscape(const string& text)
{
    static const char* HEX = "0123456789abcdef";
    string out;
    for (size_t i = 0; i < text.size(); i++)
    {
        unsigned char c = static_cast<unsigned char>(text[i]);
        if (c == '"')       out += "\\\"";
        else if (c == '\\') out += "\\\\";
        else if (c == '\n') out += "\\n";
        else if (c == '\r') out += "\\r";
        else if (c == '\t') out += "\\t";
        else if (c < 0x20)
        {
            out += "\\u00";
            out += HEX[c >> 4];
            out += HEX[c & 15];
        }
        else out += static_cast<char>(c);
    }
    return out;
}

static string jsonString(const string& text)
{
    return "\"" + jsonEscape(text) + "\"";
}

static string tagsJson(const TagNode* head)
{
    string out = "[";
    for (const TagNode* tag = head; tag != nullptr; tag = tag->next)
    {
        out += jsonString(tag->tag);
        if (tag->next != nullptr) out += ",";
    }
    return out + "]";
}

static string docSummaryJson(const Document& doc)
{
    return "{\"id\":" + to_string(doc.id) +
           ",\"title\":" + jsonString(doc.title) +
           ",\"category\":" + jsonString(doc.category) +
           ",\"description\":" + jsonString(doc.description) +
           ",\"tags\":" + tagsJson(doc.tags) + "}";
}

static string docDetailJson(SystemManager& manager, const Document& doc)
{
    string out = "{\"id\":" + to_string(doc.id) +
                 ",\"title\":" + jsonString(doc.title) +
                 ",\"category\":" + jsonString(doc.category) +
                 ",\"description\":" + jsonString(doc.description) +
                 ",\"content\":" + jsonString(doc.content) +
                 ",\"tags\":" + tagsJson(doc.tags) + ",\"related\":[";

    int ids[MAX_RESULTS];
    int weights[MAX_RESULTS];
    int count = manager.getRelated(doc.id, ids, weights, MAX_RESULTS);
    bool first = true;
    for (int i = 0; i < count; i++)
    {
        const Document* related = manager.getDocument(ids[i]);
        if (related == nullptr) continue;
        if (!first) out += ",";
        first = false;
        out += "{\"id\":" + to_string(related->id) +
               ",\"title\":" + jsonString(related->title) +
               ",\"weight\":" + to_string(weights[i]) +
               ",\"sharedTags\":" + jsonString(manager.sharedTagsText(doc.id, related->id)) + "}";
    }
    return out + "]}";
}

static string idListJson(SystemManager& manager, const int* ids, int count)
{
    string out = "[";
    bool first = true;
    for (int i = 0; i < count; i++)
    {
        const Document* doc = manager.getDocument(ids[i]);
        if (doc == nullptr) continue;
        if (!first) out += ",";
        first = false;
        out += docSummaryJson(*doc);
    }
    return out + "]";
}

static string statsJson(const HashStats& s)
{
    ostringstream load;
    load.precision(3);
    load << fixed << s.loadFactor;
    return "{\"entries\":" + to_string(s.entries) +
           ",\"bucketsUsed\":" + to_string(s.bucketsUsed) +
           ",\"bucketCount\":" + to_string(s.bucketCount) +
           ",\"longestChain\":" + to_string(s.longestChain) +
           ",\"loadFactor\":" + load.str() + "}";
}

// ===================================================================== request handling

struct Response
{
    int status;
    string contentType;
    string body;
    Response() : status(200), contentType("application/json; charset=utf-8") {}
};

static void setJson(Response& r, int status, const string& body)
{
    r.status = status;
    r.contentType = "application/json; charset=utf-8";
    r.body = body;
}

static void setError(Response& r, int status, const string& message)
{
    setJson(r, status, "{\"error\":" + jsonString(message) + "}");
}

static string readTextFile(const string& path, bool& found)
{
    ifstream file(path.c_str(), ios::binary);
    if (!file.is_open())
    {
        found = false;
        return "";
    }
    found = true;
    ostringstream buffer;
    buffer << file.rdbuf();
    return buffer.str();
}

static void route(const string& method, const string& path, const Params& query, const Params& form,
                  SystemManager& manager, const string& pagePath, bool& running, Response& r)
{
    // ---- the page itself ----
    if (path == "/" || path == "/index.html")
    {
        if (method != "GET") { setError(r, 405, "Method not allowed"); return; }
        bool found = false;
        string page = readTextFile(pagePath, found);
        r.contentType = "text/html; charset=utf-8";
        if (!found)
        {
            r.status = 404;
            r.body = "<h1>index.html not found</h1><p>Put <b>" + pagePath +
                     "</b> in the same folder as the program's data file (the Visual Studio project folder) and reload.</p>";
        }
        else
        {
            r.status = 200;
            r.body = page;
        }
        return;
    }
    if (path == "/favicon.ico")
    {
        r.status = 204;
        r.body = "";
        r.contentType = "image/x-icon";
        return;
    }

    // ---- read-only API (GET) ----
    if (path == "/api/documents" && method == "GET")
    {
        string out = "[";
        for (int i = 0; i < manager.getDocumentCount(); i++)
        {
            const Document* doc = manager.getDocumentAt(i);
            if (i > 0) out += ",";
            out += docSummaryJson(*doc);
        }
        setJson(r, 200, out + "]");
        return;
    }

    if (path == "/api/document" && method == "GET")
    {
        int id = 0;
        if (!parseInt(query.get("id"), id)) { setError(r, 400, "Please enter a whole-number ID"); return; }
        const Document* doc = manager.findDocumentById(id);      // BST lookup
        if (doc == nullptr) { setError(r, 404, "No document with ID " + to_string(id)); return; }
        setJson(r, 200, docDetailJson(manager, *doc));
        return;
    }

    if (path == "/api/search" && method == "GET")
    {
        string keyword = trimText(query.get("q"));
        if (keyword.empty()) { setError(r, 400, "Please type a keyword"); return; }
        manager.recordSearch(keyword);
        int ids[MAX_RESULTS];
        int count = manager.searchKeyword(keyword, ids, MAX_RESULTS);   // hash table lookup
        setJson(r, 200, "{\"query\":" + jsonString(keyword) + ",\"count\":" + to_string(count) +
                        ",\"results\":" + idListJson(manager, ids, count) + "}");
        return;
    }

    if (path == "/api/title" && method == "GET")
    {
        string title = trimText(query.get("q"));
        if (title.empty()) { setError(r, 400, "Please type a title"); return; }
        const Document* doc = manager.findDocumentByTitle(title);        // AVL lookup
        if (doc == nullptr) { setError(r, 404, "No document with that title"); return; }
        setJson(r, 200, docDetailJson(manager, *doc));
        return;
    }

    if (path == "/api/categories" && method == "GET")
    {
        string names[200];
        int count = manager.getCategories(names, 200);
        string out = "[";
        for (int i = 0; i < count; i++)
        {
            int ids[MAX_RESULTS];
            int n = manager.getCategoryDocuments(names[i], ids, MAX_RESULTS);
            if (i > 0) out += ",";
            out += "{\"name\":" + jsonString(names[i]) + ",\"count\":" + to_string(n) + "}";
        }
        setJson(r, 200, out + "]");
        return;
    }

    if (path == "/api/category" && method == "GET")
    {
        int ids[MAX_RESULTS];
        int count = manager.getCategoryDocuments(query.get("name"), ids, MAX_RESULTS);
        setJson(r, 200, idListJson(manager, ids, count));
        return;
    }

    if (path == "/api/history" && method == "GET")
    {
        string items[MAX_HISTORY + 1];
        int count = manager.getSearchHistory(items, MAX_HISTORY);
        string out = "[";
        for (int i = 0; i < count; i++)
        {
            if (i > 0) out += ",";
            out += jsonString(items[i]);
        }
        setJson(r, 200, out + "]");
        return;
    }

    if (path == "/api/compare" && method == "GET")
    {
        int n = 0;
        if (!parseInt(query.get("n"), n))
        {
            n = manager.getDocumentCount();
            if (n < 8) n = 30;
        }
        if (n < 1) n = 1;
        if (n > 2000) n = 2000;
        ComparisonResult c = compareTrees(n);
        setJson(r, 200, "{\"n\":" + to_string(c.n) +
                        ",\"bstAscending\":" + to_string(c.bstAscending) +
                        ",\"avlAscending\":" + to_string(c.avlAscending) +
                        ",\"bstMixed\":" + to_string(c.bstMixed) +
                        ",\"avlMixed\":" + to_string(c.avlMixed) +
                        ",\"minimumPossible\":" + to_string(c.minimumPossible) + "}");
        return;
    }

    if (path == "/api/stats" && method == "GET")
    {
        setJson(r, 200, "{\"documents\":" + to_string(manager.getDocumentCount()) +
                        ",\"edges\":" + to_string(manager.getEdgeCount()) +
                        ",\"idIndexHeight\":" + to_string(manager.getIdIndexHeight()) +
                        ",\"titleIndexHeight\":" + to_string(manager.getTitleIndexHeight()) +
                        ",\"keyword\":" + statsJson(manager.getKeywordStats()) +
                        ",\"category\":" + statsJson(manager.getCategoryStats()) + "}");
        return;
    }

    if (path == "/api/verify" && method == "GET")
    {
        string report;
        bool ok = manager.verifyConsistency(report);
        setJson(r, 200, "{\"ok\":" + string(ok ? "true" : "false") + ",\"report\":" + jsonString(report) + "}");
        return;
    }

    // ---- changing data (POST only) ----
    if (path == "/api/add" && method == "POST")
    {
        int id = 0;
        if (!parseInt(form.get("id"), id))
        {
            setJson(r, 200, "{\"ok\":false,\"error\":\"ID must be a whole number\"}");
            return;
        }
        bool added = manager.addDocumentToSystem(id, form.get("title"), form.get("category"),
                                                 form.get("description"), form.get("content"), form.get("tags"));
        if (added)
            setJson(r, 200, "{\"ok\":true,\"id\":" + to_string(id) + "}");
        else
            setJson(r, 200, "{\"ok\":false,\"error\":" + jsonString(manager.getLastError()) + "}");
        return;
    }

    if (path == "/api/delete" && method == "POST")
    {
        int id = 0;
        if (!parseInt(query.get("id"), id))
        {
            setJson(r, 200, "{\"ok\":false,\"error\":\"ID must be a whole number\"}");
            return;
        }
        if (manager.deleteDocumentFromSystem(id))
            setJson(r, 200, "{\"ok\":true}");
        else
            setJson(r, 200, "{\"ok\":false,\"error\":" + jsonString(manager.getLastError()) + "}");
        return;
    }

    if (path == "/api/shutdown" && method == "POST")
    {
        running = false;
        setJson(r, 200, "{\"ok\":true}");
        return;
    }

    if (path.compare(0, 5, "/api/") == 0)
    {
        setError(r, 404, "Unknown API call");
        return;
    }
    setError(r, 404, "Not found");
}

static const char* statusText(int status)
{
    switch (status)
    {
        case 200: return "OK";
        case 204: return "No Content";
        case 400: return "Bad Request";
        case 403: return "Forbidden";
        case 404: return "Not Found";
        case 405: return "Method Not Allowed";
        case 413: return "Payload Too Large";
        default:  return "Error";
    }
}

// ===================================================================== sockets

static bool sendAll(SocketHandle socketHandle, const string& data)
{
    size_t sent = 0;
    while (sent < data.size())
    {
        size_t remaining = data.size() - sent;
        int chunk = remaining > 65536 ? 65536 : static_cast<int>(remaining);
        int n = static_cast<int>(::send(socketHandle, data.data() + sent, chunk, SEND_FLAGS));
        if (n <= 0)
        {
            return false;
        }
        sent += static_cast<size_t>(n);
    }
    return true;
}

static void sendResponse(SocketHandle client, const Response& r)
{
    string head = "HTTP/1.1 " + to_string(r.status) + " " + statusText(r.status) + "\r\n";
    head += "Content-Type: " + r.contentType + "\r\n";
    head += "Content-Length: " + to_string(r.body.size()) + "\r\n";
    head += "Cache-Control: no-store\r\n";
    head += "X-Content-Type-Options: nosniff\r\n";
    head += "Connection: close\r\n\r\n";
    sendAll(client, head);
    if (!r.body.empty())
    {
        sendAll(client, r.body);
    }
}

static void setReceiveTimeout(SocketHandle client)
{
    // A browser may open a connection and send nothing; do not wait forever.
#ifdef _WIN32
    DWORD milliseconds = 1500;
    ::setsockopt(client, SOL_SOCKET, SO_RCVTIMEO, reinterpret_cast<const char*>(&milliseconds), sizeof(milliseconds));
#else
    struct timeval timeout;
    timeout.tv_sec = 1;
    timeout.tv_usec = 500000;
    ::setsockopt(client, SOL_SOCKET, SO_RCVTIMEO, &timeout, sizeof(timeout));
#endif
}

// Reads one request: headers, then the body (if Content-Length says so).
// Returns 0 = ok, 400/413 = reject with that status, -1 = nothing usable (just close).
static int readRequest(SocketHandle client, string& headerText, string& body)
{
    string data;
    char buffer[4096];
    size_t headerEnd = string::npos;

    while (headerEnd == string::npos)
    {
        int n = static_cast<int>(::recv(client, buffer, sizeof(buffer), 0));
        if (n <= 0)
        {
            return -1;
        }
        data.append(buffer, static_cast<size_t>(n));
        if (data.size() > static_cast<size_t>(MAX_REQUEST_BYTES))
        {
            return 413;
        }
        headerEnd = data.find("\r\n\r\n");
    }

    headerText = data.substr(0, headerEnd);
    body = data.substr(headerEnd + 4);

    int contentLength = 0;
    string lengthText = findHeader(headerText, "content-length");
    if (!lengthText.empty() && !parseInt(lengthText, contentLength))
    {
        return 400;
    }
    if (contentLength < 0)
    {
        return 400;
    }
    if (contentLength > MAX_REQUEST_BYTES)
    {
        return 413;
    }

    while (static_cast<int>(body.size()) < contentLength)
    {
        int n = static_cast<int>(::recv(client, buffer, sizeof(buffer), 0));
        if (n <= 0)
        {
            return 400;
        }
        body.append(buffer, static_cast<size_t>(n));
    }
    if (static_cast<int>(body.size()) > contentLength)
    {
        body.resize(static_cast<size_t>(contentLength));
    }
    return 0;
}

static void handleConnection(SocketHandle client, SystemManager& manager, const string& pagePath, bool& running)
{
    setReceiveTimeout(client);

    string headerText;
    string body;
    int status = readRequest(client, headerText, body);
    if (status == -1)
    {
        return;
    }

    Response response;
    if (status != 0)
    {
        setError(response, status, status == 413 ? "Request too large" : "Bad request");
        sendResponse(client, response);
        return;
    }

    // Request line: METHOD target HTTP/1.1
    size_t lineEnd = headerText.find("\r\n");
    string requestLine = headerText.substr(0, lineEnd == string::npos ? headerText.size() : lineEnd);
    size_t firstSpace = requestLine.find(' ');
    size_t secondSpace = (firstSpace == string::npos) ? string::npos : requestLine.find(' ', firstSpace + 1);
    if (firstSpace == string::npos || secondSpace == string::npos)
    {
        setError(response, 400, "Bad request");
        sendResponse(client, response);
        return;
    }
    string method = requestLine.substr(0, firstSpace);
    string target = requestLine.substr(firstSpace + 1, secondSpace - firstSpace - 1);

    // Only this computer's own pages may talk to the server.
    string host = toLower(findHeader(headerText, "host"));
    size_t colon = host.find(':');
    if (colon != string::npos)
    {
        host = host.substr(0, colon);
    }
    if (host != "localhost" && host != "127.0.0.1")
    {
        setError(response, 403, "Forbidden");
        sendResponse(client, response);
        return;
    }
    if (method == "POST" && toLower(findHeader(headerText, "x-requested-with")) != "legalmate")
    {
        setError(response, 403, "Forbidden");
        sendResponse(client, response);
        return;
    }
    if (method != "GET" && method != "POST")
    {
        setError(response, 405, "Method not allowed");
        sendResponse(client, response);
        return;
    }

    string path = target;
    Params query;
    size_t question = target.find('?');
    if (question != string::npos)
    {
        path = target.substr(0, question);
        parseParams(target.substr(question + 1), query);
    }
    Params form;
    if (method == "POST")
    {
        parseParams(body, form);
    }

    cout << "  [web] " << method << " " << path << endl;
    route(method, path, query, form, manager, pagePath, running, response);
    sendResponse(client, response);
}

// ===================================================================== public function

bool runWebServer(SystemManager& manager, int startPort, const string& pagePath, bool openBrowser)
{
#ifdef _WIN32
    WSADATA wsaData;
    if (WSAStartup(MAKEWORD(2, 2), &wsaData) != 0)
    {
        cout << "Could not start the network library." << endl;
        return false;
    }
#endif

    SocketHandle listener = ::socket(AF_INET, SOCK_STREAM, 0);
    if (listener == NO_SOCKET)
    {
        cout << "Could not create a network socket." << endl;
#ifdef _WIN32
        WSACleanup();
#endif
        return false;
    }

#ifndef _WIN32
    int yes = 1;
    ::setsockopt(listener, SOL_SOCKET, SO_REUSEADDR, &yes, sizeof(yes));
#endif

    int port = startPort;
    bool bound = false;
    for (int attempt = 0; attempt < 10 && !bound; attempt++)
    {
        sockaddr_in address;
        address.sin_family = AF_INET;
        address.sin_port = htons(static_cast<unsigned short>(port));
        address.sin_addr.s_addr = htonl(INADDR_LOOPBACK);     // this computer only
        for (size_t i = 0; i < sizeof(address.sin_zero); i++)
        {
            address.sin_zero[i] = 0;
        }

        if (::bind(listener, reinterpret_cast<sockaddr*>(&address), sizeof(address)) == 0)
        {
            bound = true;
        }
        else
        {
            port++;
        }
    }

    if (!bound || ::listen(listener, 8) != 0)
    {
        cout << "Could not open a port between " << startPort << " and " << (startPort + 9)
             << ". Close other programs that use them and try again." << endl;
        closeSocket(listener);
#ifdef _WIN32
        WSACleanup();
#endif
        return false;
    }

    string url = "http://localhost:" + to_string(port) + "/";
    cout << "LegalMate web interface is running at " << url << endl;
    cout << "Open that address in your browser. Press the Stop button in the page"
         << " (or Ctrl+C here) to stop." << endl;

#ifdef _WIN32
    if (openBrowser)
    {
        std::system(("start \"\" \"" + url + "\"").c_str());
    }
#else
    (void)openBrowser;
#endif

    bool running = true;
    int failures = 0;
    while (running && failures < 20)
    {
        SocketHandle client = ::accept(listener, nullptr, nullptr);
        if (client == NO_SOCKET)
        {
            failures++;
            continue;
        }
        failures = 0;
        handleConnection(client, manager, pagePath, running);
        closeSocket(client);
    }

    closeSocket(listener);
#ifdef _WIN32
    WSACleanup();
#endif
    return true;
}
