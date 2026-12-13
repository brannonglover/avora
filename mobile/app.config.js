const packageJson = require('./package.json');

const version = packageJson.version;

function getBuildNumber() {
  if (process.env.APP_BUILD_NUMBER) return process.env.APP_BUILD_NUMBER;
  const now = new Date();
  const pad = (n) => String(n).padStart(2, '0');
  return `${now.getFullYear()}${pad(now.getMonth() + 1)}${pad(now.getDate())}${pad(now.getHours())}${pad(now.getMinutes())}${pad(now.getSeconds())}`;
}

// Android versionCode must be a positive 32-bit integer.
// Minutes since 2024-01-01 gives ~4,000 years of headroom.
function getVersionCode() {
  if (process.env.APP_BUILD_NUMBER) return parseInt(process.env.APP_BUILD_NUMBER, 10);
  const epoch = new Date('2024-01-01T00:00:00Z').getTime();
  return Math.floor((Date.now() - epoch) / 60_000);
}

const buildNumber = getBuildNumber();
const versionCode = getVersionCode();

module.exports = {
  expo: {
    name: 'Avora',
    slug: 'avora',
    owner: 'brannonglover',
    scheme: 'avora',
    version,
    orientation: 'default',
    icon: './assets/icon.png',
    userInterfaceStyle: 'dark',
    backgroundColor: '#101418',
    ios: {
      bundleIdentifier: 'com.avora.browser',
      buildNumber,
      // Required for the default browser entitlement. Merged with `scheme`
      // above; src/app/+native-intent.tsx opens these links in a new tab.
      scheme: ['http', 'https'],
      // Lets iOS offer Avora under Settings → Apps → Default Browser App.
      // Apple granted it for com.avora.browser on 2026-11-18; see
      // docs/DEFAULT_BROWSER.md.
      entitlements: {
        'com.apple.developer.web-browser': true,
      },
      supportsTablet: true,
      config: {
        usesNonExemptEncryption: false,
      },
      infoPlist: {
        NSAppTransportSecurity: {
          NSAllowsArbitraryLoads: true,
        },
        // iOS terminates the app if WebKit touches a privacy-protected
        // resource without its usage string: "Save to Photos" on a
        // long-pressed image, and camera/mic from a page's file input or
        // getUserMedia.
        NSPhotoLibraryAddUsageDescription:
          'Avora saves images you choose from web pages to your photo library.',
        NSCameraUsageDescription:
          'Websites you visit can ask to use the camera, for example to take a photo to upload.',
        NSMicrophoneUsageDescription:
          'Websites you visit can ask to use the microphone, for example for calls or voice input.',
      },
    },
    android: {
      package: 'com.avora.browser',
      versionCode,
      adaptiveIcon: {
        backgroundColor: '#101418',
        foregroundImage: './assets/android-icon-foreground.png',
        backgroundImage: './assets/android-icon-background.png',
        monochromeImage: './assets/android-icon-monochrome.png',
      },
      predictiveBackGestureEnabled: false,
    },
    web: {
      favicon: './assets/favicon.png',
    },
    plugins: [
      'expo-router',
      [
        'expo-build-properties',
        {
          android: {
            usesCleartextTraffic: true,
          },
        },
      ],
      [
        'expo-splash-screen',
        {
          image: './assets/splash-icon.png',
          imageWidth: 160,
          backgroundColor: '#101418',
        },
      ],
      'expo-secure-store',
    ],
    experiments: {
      typedRoutes: true,
    },
    extra: {
      eas: {
        projectId: '432af8f9-a941-4ce4-affc-fe63a00616c0',
      },
    },
  },
};
