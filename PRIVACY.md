# Privacy Policy — Aether Browser

**Last updated: December 30, 2026**  
**Applies to: Aether Browser Beta 1.0 for Windows (builds 10112 to 10114)**

Aether Browser is an independent desktop browser maintained through the [Aether Browser project](https://github.com/UserMsOficial/Alysson-s-bowser) by GitHub user [UserMsOficial](https://github.com/UserMsOficial). This policy explains how the browser handles information, what is stored on your device, and when information is sent to external services.

## 1. Data collection by Aether Browser

Aether Browser does not require an Aether account to browse the web. Its browser-specific features do not include a project-operated browsing-history upload, cloud synchronization service, advertising profile, or analytics reporting service. The browser processes information locally to provide its features.

This does not mean that the browser never communicates over the internet. Websites, the Microsoft Edge WebView2 Runtime and the external services described below can receive and process information.

## 2. Information stored on your device

Depending on your usage and settings, Aether Browser may store:

- Preferences, site-specific rules, identity assignments and privacy settings.
- Browsing history (including addresses and page titles), bookmarks, website icons and saved tabs.
- Download records, file locations, background transfer links and transfer status.
- Installed extension information, permissions and extension files.
- Cookies, website storage, cached content, sign-in sessions, and passwords if password saving is enabled, as managed by WebView2.
- Diagnostic information, including application and runtime events, error codes, timestamps and performance measurements.

The browser profile is normally stored in `%LOCALAPPDATA%\AetherBrowser`. Upgraded installations may retain their previous profile directory. The browser uses Windows Data Protection API (DPAPI) under the current Windows user account to protect its saved profile and backup, download records, background transfer records and extension metadata. WebView2 separately manages cookies, passwords, cache and other website data. Not every local file is encrypted by Aether Browser.

Password import is optional. The browser reads a local CSV and stores accepted HTTPS credentials in a separate DPAPI-protected vault (passwords.dat). Passwords are shown on request for a matching site in the default identity, without autofill. Someone with access to your unlocked Windows account may view them. Clearing passwords for Default or All also removes the vault. The source CSV remains unchanged. Delete it when no longer needed. Exported bookmark HTML is unencrypted and may contain private links.

Deferring an update stores its build number and reminder time locally. The panel uses its own profile during sign-in with supported identity providers such as Google, Microsoft and Apple. Those providers receive requests during sign-in.

General autofill is disabled by the application. Password saving is off by default in the standard profile and can be enabled in settings. Additional browsing identities and isolated tabs do not use the application's standard password-saving option.

Local diagnostics may be written to `logs.txt` and a rotated previous log in the application or profile folder. They are intended for troubleshooting, not automatic upload to the project. Review these files before sharing them with anyone.

### Local accounts in build 10113

Aether Accounts stores account names, colors, optional pictures, the selected profile identifier and optional salted password verifiers locally. The catalog in `Accounts/accounts.db` uses SQLite with a Windows DPAPI-protected payload. Aether does not upload these details, require an email address or provide cloud recovery. The profile photo is cropped and re-encoded on your device. The original file is untouched.

The Main account keeps your original profile. Each new account has its own WebView2 folder, saved browser state, vault, extensions and download records. Site identities share bookmarks and history only within their local account. Clear data applies within the current account. Update files, diagnostic logs and downloaded files may be accessible across accounts. Guest starts a separate private session. Files you download in Guest remain on disk.

The optional password gates access through the browser. It does not encrypt all profile files with that password or prevent other programs or people with access to your Windows session from reading data. For shared computers, use separate Windows accounts. There is no password reset service.

## 3. Websites, sign-ins and search engines

When you visit a website, enter a search, submit a form, sign in to an account (such as Gmail), upload a file or download content, the destination website and its service providers may receive your IP address, browser information, requested addresses, cookies, and the information you provide to them.

Search terms entered for a web search are sent to the search provider you select: Google, DuckDuckGo, Bing or Brave. In earlier builds, the optional ChatGPT panel and links to other online services connect to their respective providers when used. That panel used a separate browsing profile and did not automatically receive the contents of your other tabs.

Aether Browser does not operate the accounts you use on third-party websites. Their own privacy policies apply to their processing of your information.

## 4. Microsoft Edge WebView2 and SmartScreen

Aether Browser uses the Microsoft Edge WebView2 Evergreen Runtime, including Microsoft Defender SmartScreen reputation checking. SmartScreen collects and sends information to Microsoft to help identify potentially unsafe websites, downloads and applications, as described in Microsoft's privacy documentation.

WebView2 collects required diagnostic data for security, reliability and maintenance; optional diagnostic data depends on your Windows diagnostic-data settings. WebView2 may also generate and transmit crash reports to Microsoft. These activities are separate from Aether Browser's own local diagnostics.

You can manage optional diagnostic data through Windows Settings → Privacy & security → Diagnostics & feedback.

- [Microsoft Privacy Statement](https://privacy.microsoft.com/en-us/privacystatement)
- [Data and privacy in WebView2](https://learn.microsoft.com/en-us/microsoft-edge/webview2/concepts/data-privacy)

## 5. Other network connections

| Service | Purpose and information involved |
| --- | --- |
| GitHub | The normal browser window checks for software updates at startup and periodically. Requests retrieve release and signed update metadata; downloading an update retrieves its files. GitHub may receive ordinary network request information, such as IP address and request headers. |
| EasyList / EasyPrivacy | The Shield can retrieve advertising and tracking filter lists, including EasyList Portuguese, from their distribution servers. Filtering takes place locally; browsing history is not sent to those servers for matching. Automatic list updates can be disabled. |
| Google Chrome Web Store | Installing supported store extensions, or enabling their automatic updates, can send the extension identifier and ordinary request information to Google's download servers. |
| BBC | Opening the News page in a normal window can fetch the BBC RSS feed for the interface language. Your browsing history is not sent to BBC for this feature. |
| Open-Meteo (through build 10113) | If you configure the weather feature, the city name you enter is sent to the geocoding service, and the resulting coordinates are sent to the weather service. Remove the configured city to stop these weather requests. |
| Preconnection | If enabled, the browser may initiate network connections to up to two domains from local browsing history before you explicitly open those pages. This can reveal your IP address and network interest to those services. You can turn this feature off. |
| Windows services | Installation and maintenance of WebView2, background downloads (BITS through build 10113), download reputation checks, and other Windows features may contact Microsoft or the destination server as necessary. |

External providers may also process request times, technical identifiers and connection information under their own policies, potentially outside your country.

## 6. Cookies, tracking protection and permissions

The browser uses WebView2 profiles for cookies and website storage. Aether Shield evaluates supported advertising and tracking rules on your device. Tracking protection and cookie controls may be adjusted in settings. No blocker can prevent every form of tracking, and some settings depend on the WebView2 Runtime.

Sensitive website permissions, such as camera, microphone and location, are subject to the browser's permission controls. Users can restrict requests and reset existing website permissions. Information you choose to provide to an authorized website is handled by that website.

## 7. Private browsing and browsing identities

Personal, Work and Secondary browsing identities use separate WebView2 cookie and storage profiles. Some application-level information, including ordinary history, bookmarks and the download list, is shared across normal identities.

Private windows and isolated tabs are intended to avoid saving their browsing activity to Aether Browser's normal history and session restoration. Isolated tabs use an additional WebView2 environment with InPrivate mode, restrict HTTP navigation and disable extensions and saved passwords.

Private browsing is not an anonymity service. Websites, internet providers, network administrators, Windows, and other software may still observe activity. Downloaded files remain on your device. Separate identities are not separate Windows security accounts.

## 8. Extensions and imported data

You may import bookmarks and browsing history using the browser's import tools. Imported information is used locally for the related browser features. The original data source may remain on your device.

Extensions can access websites and information allowed by their permissions. Aether Browser checks supported store package signatures and restricts certain high-risk permissions, but a verified package is not a guarantee of privacy or safety. Review the permissions and privacy policy of each extension before installing it. Extensions can communicate with third parties independently of the browser's own features.

## 9. Retention and your privacy choices

Locally saved information remains on your device until removed through applicable browser controls or by deleting the relevant local files. A backup may retain a previous profile generation. WebView2 data and third-party records follow their respective storage and retention practices.

Depending on your settings and profile, you can:

- Disable local history recording or clear browsing history and the saved session on normal exit.
- Choose one identity or all to clear site data, cache, stored passwords or permission settings. Open sites can create new data. Private windows manage their own temporary profiles.
- Remove bookmarks, clear download history, disable password saving and clear saved passwords.
- Clear WebView2 site data and cache, and reset site settings and permissions. Clearing site data may sign you out.
- Disable optional preconnection, filter-list updates and store extension updates.
- Remove installed extensions or use a private window or isolated tab.

Uninstalling Aether Browser normally preserves the local profile and shared WebView2 Runtime. To remove remaining browser-specific local data, close the browser and remove its profile directory and any retained application diagnostic files, after backing up information you want to keep. Downloaded files and original imported data are separate and must be removed separately if desired. Deleting local data does not delete information previously sent to websites or external providers.

## 10. Feedback, support and privacy requests

You can use the [official GitHub issue tracker](https://github.com/UserMsOficial/Alysson-s-bowser/issues) to contact the project maintainer about privacy questions and request a suitable private contact channel where necessary.

The optional Shield compatibility report allows you to review a report before opening GitHub. Continuing sends the reviewed report text, which can include site and blocked domains, to GitHub as part of the issue creation address. You decide whether to publish it as an issue. Do not include passwords, authentication tokens, financial information, private browsing records, or other sensitive data in public GitHub issues. Information you voluntarily share with the project is used to address your report or request; public GitHub contributions are also subject to GitHub's own policies.

Where applicable, you may exercise privacy rights concerning personal information handled by the project, including requesting information, access, correction or deletion, subject to the limits of applicable law. Requests concerning data handled independently by third parties should be directed to those providers.

## 11. Security and policy updates

Aether Browser uses platform security measures, local data protection, certificate validation and signed-update verification to help protect user information. These measures reduce risks but cannot guarantee absolute security, complete anonymity or protection against compromised devices, websites or third-party software.

This policy is specific to the stated release and may be updated as the browser's data handling changes. The current policy and its revision history are available in the official project repository.

## Changes in build 10114

History moves to a per-account SQLite file encrypted with Windows DPAPI. A portable backup is optional. The browser encrypts bookmarks and history locally with a password you choose. The backup excludes passwords, cookies and session tokens stored by WebView2. Bookmarks and URLs can still contain private information. Keep the file and its password safe. We cannot reset this password.

News loads when you open its tab. Weather, the ChatGPT panel and new BITS transfers are removed. Earlier data may remain on disk. Clear all identities to remove old panel browsing data.
