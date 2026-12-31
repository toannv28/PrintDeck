// ---- LAN management page ----
// HTTP only: do not expose port 80 to the Internet. Digest + CSRF token.
bool webAuthenticated() {
  if (webServer.authenticate("admin", adminSecret80())) return true;
  webServer.requestAuthentication(DIGEST_AUTH, "BambuMonitor");
  return false;
}
bool settingsFramePath(const String& path){
  for(const char* p:{"/device","/connection","/discovery","/companion","/share","/ui","/connected","/notifications","/automation","/automation-advanced","/led",
      "/led-preview","/analytics","/intelligence","/events","/reliability","/diagnostics","/firmware",
      "/display-restore","/config-restore","/personal","/fleet","/performance","/product","/security","/profiles","/hardware","/soak","/performance-resume","/telegram-test","/configure","/reset","/ota-upload"})
    if(path==p)return true;
  return false;
}
void webHeaders() {
  webServer.sendHeader("Cache-Control", "no-store");
  bool embedded=settingsFramePath(webServer.uri());
  webServer.sendHeader("X-Frame-Options", embedded?"SAMEORIGIN":"DENY");
  webServer.sendHeader("Content-Security-Policy",embedded?"frame-ancestors 'self'":"frame-ancestors 'none'");
  webServer.sendHeader("X-Content-Type-Options", "nosniff");
  webServer.sendHeader("Referrer-Policy", "no-referrer");
}
void handleAction(PendingAction action) {
  if (!webAuthenticated()) return;
  webHeaders();
  if (!webServer.hasArg("token") || webServer.arg("token") != csrfToken) {
    webServer.send(403, "text/plain", "Invalid token. Reload the dashboard.");
    return;
  }
  if (pendingAction != NO_ACTION) {
    webServer.send(409, "text/plain", "Action already pending.");
    return;
  }
  if (action == RECONFIGURE && !markSetupNext()) {
    webServer.send(500, "text/plain", "Could not save setup flag.");
    return;
  }
  pendingAction = action;
  webServer.send(200, "text/plain", "Restarting. Connect to PrintDeck-Setup and read the password on TFT.");
}
