#pragma once
#include <atomic>
#include <memory>
#include <string>
#include "esphome/core/component.h"
#include "esphome/components/web_server_base/web_server_base.h"
#include "../sd_mmc_card/sd_mmc_card.h"

namespace esphome {
namespace sd_file_server {

class SDFileServer : public Component, public AsyncWebHandler {
 public:
  SDFileServer(web_server_base::WebServerBase *);
  void setup() override;
  void loop() override;
  // Start after the network like web_server; starting the HTTP server earlier fails.
  float get_setup_priority() const override { return setup_priority::WIFI - 1.0f; }
  void dump_config() override;
  bool canHandle(AsyncWebServerRequest *request) const override;
  void handleRequest(AsyncWebServerRequest *request) override;
  void handleUpload(AsyncWebServerRequest *request, const std::string &filename, size_t index, uint8_t *data, size_t len,
                    bool final) override;
  bool isRequestHandlerTrivial() const override { return false; }

  void set_url_prefix(std::string const &);
  void set_root_path(std::string const &);
  void set_sd_mmc_card(sd_mmc_card::SdMmc *);
  void set_deletion_enabled(bool);
  void set_download_enabled(bool);
  void set_upload_enabled(bool);
  // Expected value of the Authorization header ("Basic <base64>"); no login when not set
  void set_auth_header(const char *header) { this->auth_header_ = header; }

 protected:
  web_server_base::WebServerBase *base_;
  sd_mmc_card::SdMmc *sd_mmc_card_;

  // Upload state: pieces are collected and written in large blocks.
  static constexpr size_t UPLOAD_BUFFER_SIZE = 32 * 1024;
  std::unique_ptr<uint8_t[]> upload_buffer_;
  size_t upload_buffered_{0};
  std::string upload_path_;
  bool upload_started_{false};
  bool upload_written_{false};
  std::atomic<bool> upload_done_{false};  // set by the web server task, read in loop()
  const char *upload_error_{nullptr};
  void flush_upload_();
  void finish_upload_();

  std::string url_prefix_;
  std::string root_path_;
  bool deletion_enabled_;
  bool download_enabled_;
  bool upload_enabled_;
  const char *auth_header_{nullptr};
  bool check_auth_(AsyncWebServerRequest *request) const;
  void request_auth_(AsyncWebServerRequest *request) const;

  std::string build_prefix() const;
  std::string extract_path_from_url(std::string const &) const;
  std::string build_absolute_path(std::string) const;
  void write_row(AsyncResponseStream *response, sd_mmc_card::FileInfo const &info) const;
  void handle_index(AsyncWebServerRequest *, std::string const &) const;
  void handle_get(AsyncWebServerRequest *) const;
  void handle_delete(AsyncWebServerRequest *);
  void handle_download(AsyncWebServerRequest *, std::string const &) const;
};

struct Path {
  static constexpr char separator = '/';

  /* Return the name of the file */
  static std::string file_name(std::string const &);

  /* Is the path an absolute path? */
  static bool is_absolute(std::string const &);

  /* Does the path have a trailing slash? */
  static bool trailing_slash(std::string const &);

  /* Join two path */
  static std::string join(std::string const &, std::string const &);

  static std::string remove_root_path(std::string path, std::string const &root);

  static std::vector<std::string> split_path(std::string path);

  static std::string extension(std::string const &);

  static std::string file_type(std::string const &);

  static std::string mime_type(std::string const &);
};

}  // namespace sd_file_server
}  // namespace esphome