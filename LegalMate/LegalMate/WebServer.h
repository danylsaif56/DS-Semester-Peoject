#ifndef WEBSERVER_H
#define WEBSERVER_H

#include <string>
#include "SystemManager.h"

// A tiny web server for the browser interface. It serves one HTML page
// (pagePath) and a JSON API, and answers every request by calling
// SystemManager - so the page uses the real BST, AVL tree, hash tables,
// linked lists and graph of this program.
//
// It listens on this computer only (127.0.0.1). If startPort is busy the next
// ports are tried. The function returns when the page's Stop button is
// pressed, or false right away if no port could be opened.
// If openBrowser is true, the default browser is opened (Windows only).
bool runWebServer(SystemManager& manager, int startPort, const std::string& pagePath, bool openBrowser);

#endif
