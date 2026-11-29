# A312 first login setup

Create your own root password during SD installation.

After booting Debian from eMMC, find the device IP
address from the router or local console.

Connect using:

    ssh root@DEVICE_IP

Enter the password created during installation.
An SSH public key is not required.

The first interactive root login opens the setup menu.

Available settings:

- Hostname
- Timezone
- Language and locale
- Optional sudo-enabled user
- Root password
- Ethernet settings

Ethernet uses DHCP by default.

Basic configuration does not require Internet access.
Additional locales can be installed using the Internet.

Network configuration changes are restricted to the
local console to avoid interrupting SSH connections.

Select 0 to finish setup.

To reopen the configuration menu:

    a312-config

Or from a sudo-enabled account:

    sudo a312-config

The setup hook does not run for SCP, SFTP or
non-interactive SSH commands.

No common root password or private SSH key is
distributed in the image.

Use a strong unique password and keep root SSH
on a trusted local network.

The first-login feature is implemented for Debian ARMHF.
It is not an Armbian image.

The complete installation and first-login hardware
path have not yet been validated end to end.
