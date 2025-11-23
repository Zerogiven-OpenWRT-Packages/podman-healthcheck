include $(TOPDIR)/rules.mk

PKG_NAME    := podman-healthcheck
PKG_VERSION := 1.0.0
PKG_RELEASE := 1

PKG_MAINTAINER     := CSoellinger <christopher.soellinger@gmail.com>
PKG_LICENSE        := Apache License v2
PKG_LICENSE_FILES  := LICENSE

include $(INCLUDE_DIR)/package.mk

define Package/$(PKG_NAME)
  SECTION:=utils
  CATEGORY:=Utilities
  TITLE:=Podman Healthcheck Daemon
  URL:=https://github.com/Zerogiven-OpenWRT-Packages/podman-healthcheck
  MAINTAINER:=$(PKG_MAINTAINER)
  DEPENDS:=+libcurl +libjson-c +libuci +libubox
  EXTRA_DEPENDS:=podman
endef

define Package/$(PKG_NAME)/description
  A lightweight daemon that executes Podman container health checks on OpenWRT
  systems where systemd is not available. Schedules health check execution via
  Podman API based on configured intervals. Supports health check parameters
  including start-period, startup-interval, and dynamic sleep for efficiency.
endef

TARGET_CFLAGS += -Wall -Wextra $(FPIC)

# Pass library search paths explicitly using standard OpenWRT variables
define Build/Compile
	$(MAKE) -C $(PKG_BUILD_DIR) \
		CC="$(TARGET_CC)" \
		CFLAGS="$(TARGET_CFLAGS) -I$(PKG_BUILD_DIR)/include -I$(STAGING_DIR)/usr/include" \
		LDFLAGS="$(TARGET_LDFLAGS) -L$(STAGING_DIR)/usr/lib" \
		LIB="-lcurl -ljson-c -luci -lubox"
endef

define Package/$(PKG_NAME)/install
	$(INSTALL_DIR) $(1)/usr/sbin
	$(INSTALL_BIN) $(PKG_BUILD_DIR)/podman-healthcheck $(1)/usr/sbin/podman-healthcheck

	$(INSTALL_DIR) $(1)/etc/init.d
	$(INSTALL_BIN) ./files/podman-healthcheck.init $(1)/etc/init.d/podman-healthcheck

	$(INSTALL_DIR) $(1)/etc/config
	$(INSTALL_CONF) ./files/podman-healthcheck.config $(1)/etc/config/podman-healthcheck
endef

$(eval $(call BuildPackage,$(PKG_NAME)))
