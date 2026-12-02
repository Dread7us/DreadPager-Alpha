# Security and privacy

Do not commit credentials, `.env` files, AppLocal.h, raw flash/SD backups, packet captures, device logs, saved observer locations or network survey exports. Use local runtime setup. Before publishing changes, run the source-only audit and a secret scanner over staged files and history.

The built-in sources require no API tokens. HTTPS certificate verification is mandatory. The local file-sharing service is deliberately read-only and uses a generated session password.

Report a vulnerability privately through the repository's private vulnerability reporting feature when available. Do not place credentials or private captures in public issues. Include the firmware version, reproduction steps and sanitized evidence.
