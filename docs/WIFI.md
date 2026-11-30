# A312 Wi-Fi

RTL8188/rtl8xxxu has passed WPA2 authentication, DHCPv4 lease
acquisition and gateway data transmission on physical hardware.

The earlier DHCP failure occurred because networkd could not read a
configuration file with mode 0600. Use root ownership and mode 0644
for credential-free .network files. Private WPA profiles must use
mode 0600.

## Wi-Fi setup

    sudo a312-config --wifi-dhcp

Alternatively, select option 7 in a312-config.

Existing RC5 installations can use the updated setup tool from the
reviewed source directory without reinstalling Debian:

    sudo bash installer/sd/a312-config --wifi-dhcp

The tool prepares DHCP configuration only. It does not connect to an
access point or reload networking. Custom configurations are preserved.

Create a private WPA2 profile locally on the device at:

    /etc/wpa_supplicant/wpa_supplicant-wlan0.conf

The profile must be owned by root with mode 0600. Never publish the
profile, password or PSK. Remove any generated plaintext-password
comments before saving the profile.

After reviewing the configuration, use a local console or a safe
management connection to activate Wi-Fi:

    sudo networkctl reload
    sudo networkctl reconfigure wlan0
    sudo systemctl enable --now wpa_supplicant@wlan0.service
    networkctl status wlan0

Wi-Fi is optional and is not required at boot.

Hardware QA verified DHCP and gateway traffic without accepting a
wireless default route. The persistent setup helper and Wi-Fi uplink
failover still require separate hardware validation.

Existing signed RC5 artifacts and tag remain unchanged.
