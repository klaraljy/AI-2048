// Android 外壳的静态回归测试（不需要 Android SDK）：
//   - 启动器图标必须使用旧版/桌面同款的 mipmap + adaptive icon，而不是占位矢量图
//   - 系统栏样式必须在 setContentView 之后调用，避免 Android 11 的 DecorView NPE
//   - Android Debug 的引擎目标必须带优化，避免 AI 在 -O0 下每步数百毫秒
//   - AI 大包从 APK 资产加载压缩 TDL 权重；无 AI 小包不构建/打包 AI，且能被能力检测区分
//
// 运行： node tests\android-shell.test.mjs

import { existsSync, readFileSync } from 'node:fs';
import { dirname, join } from 'node:path';
import { fileURLToPath } from 'node:url';

const here = dirname(fileURLToPath(import.meta.url));
const ROOT = join(here, '..');
const ANDROID_MAIN = join(ROOT, 'android', 'app', 'src', 'main');

let failures = 0;
function check(label, condition, detail = '') {
  if (condition) {
    console.log(`  ✓ ${label}`);
  } else {
    failures += 1;
    console.error(`  ✗ ${label}${detail ? `  —— ${detail}` : ''}`);
  }
}

function pngSize(path) {
  const bytes = readFileSync(path);
  const validSignature =
    bytes.length >= 24 &&
    bytes[0] === 0x89 &&
    bytes.toString('ascii', 1, 4) === 'PNG' &&
    bytes.toString('ascii', 12, 16) === 'IHDR';
  if (!validSignature) return null;
  return { width: bytes.readUInt32BE(16), height: bytes.readUInt32BE(20) };
}

const manifest = readFileSync(join(ANDROID_MAIN, 'AndroidManifest.xml'), 'utf8');
const activity = readFileSync(
  join(ANDROID_MAIN, 'java', 'com', 'ai2048', 'workbench', 'MainActivity.java'),
  'utf8'
);
const commentless = activity
  .replace(/\/\*[\s\S]*?\*\//g, '')
  .replace(/\/\/.*$/gm, '');

console.log('android shell 测试：');

// 1. 启动器图标资源链路。
check(
  'Manifest 使用旧版/桌面同款 mipmap 图标',
  /android:icon="@mipmap\/ic_launcher"/.test(manifest) &&
    /android:roundIcon="@mipmap\/ic_launcher"/.test(manifest) &&
    !/android:icon="@drawable\//.test(manifest)
);
check('占位蓝色矢量图标已删除', !existsSync(join(ANDROID_MAIN, 'res', 'drawable', 'ic_launcher.xml')));
check('桌面 .ico 与 Android 图标生成脚本都在仓库', 
  existsSync(join(ROOT, 'assets', 'icon', 'ai2048.ico')) &&
  existsSync(join(ROOT, 'tools', 'make-android-icon.ps1')) &&
  existsSync(join(ROOT, 'tools', 'make-icon.ps1'))
);

const densities = { mdpi: 48, hdpi: 72, xhdpi: 96, xxhdpi: 144, xxxhdpi: 192 };
for (const [name, size] of Object.entries(densities)) {
  const legacy = join(ANDROID_MAIN, 'res', `mipmap-${name}`, 'ic_launcher.png');
  const foreground = join(ANDROID_MAIN, 'res', `mipmap-${name}`, 'ic_launcher_foreground.png');
  const legacySize = existsSync(legacy) ? pngSize(legacy) : null;
  const foregroundSize = existsSync(foreground) ? pngSize(foreground) : null;
  check(
    `mipmap-${name} 传统/自适应前景图标尺寸正确`,
    legacySize?.width === size &&
      legacySize?.height === size &&
      foregroundSize?.width === (size * 108) / 48 &&
      foregroundSize?.height === (size * 108) / 48,
    `legacy=${JSON.stringify(legacySize)} foreground=${JSON.stringify(foregroundSize)}`
  );
}
const adaptive = join(ANDROID_MAIN, 'res', 'mipmap-anydpi-v26', 'ic_launcher.xml');
const adaptiveXml = existsSync(adaptive) ? readFileSync(adaptive, 'utf8') : '';
check(
  'adaptive icon 指向同款前景和背景色',
  adaptiveXml.includes('@color/ic_launcher_background') &&
    adaptiveXml.includes('@mipmap/ic_launcher_foreground')
);

// 2. API 30 启动崩溃回归：必须先安装 DecorView，再读取/设置 WindowInsetsController。
const setContentViewIndex = commentless.indexOf('setContentView(rootView);');
const systemBarIndex = commentless.indexOf('applySystemBarStyle();');
const systemBarCalls = (commentless.match(/applySystemBarStyle\(\);/g) || []).length;
check(
  'setContentView 先于 applySystemBarStyle 调用',
  setContentViewIndex >= 0 && systemBarIndex > setContentViewIndex,
  `setContentView=${setContentViewIndex} applySystemBarStyle=${systemBarIndex}`
);
check('applySystemBarStyle 只调用一次', systemBarCalls === 1, `calls=${systemBarCalls}`);

// 3. Android debug 性能回归：Gradle 默认 Debug 只传 -g，曾让核心/AI/会话全部 -O0。
//    JNI 包装层自己的 -O2 不够；优化开关必须在所有第一方目标继承的接口目标上。
const rootCmake = readFileSync(join(ROOT, 'CMakeLists.txt'), 'utf8');
check(
  'Android Debug 第一方引擎接口目标启用 -O2',
  /if\(ANDROID\)[\s\S]*?target_compile_options\(ai2048_compile_options INTERFACE \$<\$<CONFIG:Debug>:-O2>\)[\s\S]*?endif\(\)/.test(
    rootCmake
  )
);

// 4. Android TDL 权重链路：JNI 需要 AssetManager，游戏会话要收到非空权重标记，
//    TDL 移植目标必须在 Android 下构建/链接并带 Debug 优化。
const nativeBridge = readFileSync(
  join(ANDROID_MAIN, 'java', 'com', 'ai2048', 'workbench', 'NativeBridge.java'),
  'utf8'
);
const jniBridge = readFileSync(join(ANDROID_MAIN, 'cpp', 'jni_bridge.cpp'), 'utf8');
const gradle = readFileSync(join(ROOT, 'android', 'app', 'build.gradle'), 'utf8');
const gameSession = readFileSync(join(ROOT, 'src', 'session', 'game_session.cpp'), 'utf8');
const androidBuild = readFileSync(join(ROOT, 'scripts', 'android-build.ps1'), 'utf8');
check(
  'Android 原生桥从 APK 资产加载打包的 TDL 权重',
  nativeBridge.includes('BuildConfig.AI_ENABLED ? "android-asset:weights/4x6patt-q8-b16.bin" : ""') &&
    jniBridge.includes('AAssetManager_fromJava') &&
    jniBridge.includes('SetAndroidAssetManager') &&
    jniBridge.includes('#if AI2048_ENABLE_AI')
);
check(
  'Android 构建链接 TDL bridge 并为其 Debug 构建加 -O2',
  /target_compile_options\(ai2048_tdl2048_bridge PRIVATE \$<\$<CONFIG:Debug>:-O2>\)/.test(
    rootCmake
  ) &&
    /target_compile_definitions\(\s*ai2048_tdl2048_bridge PRIVATE NOSHM PREFER_GENERAL_INSTRUCTIONS\s*\)/.test(
      rootCmake
    ) &&
    /target_link_libraries\(ai2048_ai PUBLIC ai2048_tdl2048_bridge\)/.test(rootCmake)
);
check(
  'TDL 上游保留 Android/Clang 兼容补丁（非 constexpr 构造）',
  readFileSync(join(ROOT, 'third_party', 'tdl2048', '2048.cpp'), 'utf8').includes(
    'inline expectimax(utils::options::option opt)'
  )
);
check(
  'Android 原生层支持关闭 AI（会话 stub + 仅链接规则必需 spawner/evaluation）',
  rootCmake.includes('option(AI2048_ENABLE_AI') &&
    rootCmake.includes('target_compile_definitions(ai2048_session PRIVATE AI2048_ENABLE_AI=') &&
    gameSession.includes('#if AI2048_ENABLE_AI') &&
    gameSession.includes('"ai_unavailable"') &&
    gameSession.includes('AdversarialSpawner')
);
check(
  'Android 提供 ai/noai 两个可并存 flavor 并由原生构建真正开关 AI',
  /flavorDimensions\s+'edition'/.test(gradle) &&
    /ai\s*\{[\s\S]*?applicationId 'com\.ai2048\.workbench'[\s\S]*?AI_ENABLED', 'true'[\s\S]*?-DAI2048_ENABLE_AI=ON/.test(gradle) &&
    /noai\s*\{[\s\S]*?applicationId 'com\.ai2048\.workbench\.noai'[\s\S]*?AI_ENABLED', 'false'[\s\S]*?-DAI2048_ENABLE_AI=OFF/.test(gradle) &&
    nativeBridge.includes('getEdition()') &&
    nativeBridge.includes('return BuildConfig.EDITION;')
);
check(
  'Android TDL 权重只进入 ai flavor，noai 不打包',
  androidBuild.includes("android\\app\\src\\ai\\assets\\weights\\4x6patt-q8-b16.bin") &&
    !existsSync(join(ROOT, 'android', 'app', 'src', 'main', 'assets', 'weights', '4x6patt-q8-b16.bin')) &&
    !existsSync(join(ROOT, 'android', 'app', 'src', 'noai', 'assets', 'weights', '4x6patt-q8-b16.bin')) &&
    existsSync(join(ROOT, 'android', 'app', 'src', 'ai', 'assets', 'weights', '4x6patt-q8-b16.bin'))
);
check(
  'noai 小包有独立应用名',
  existsSync(join(ROOT, 'android', 'app', 'src', 'noai', 'res', 'values', 'strings.xml')) &&
    readFileSync(join(ROOT, 'android', 'app', 'src', 'noai', 'res', 'values', 'strings.xml'), 'utf8').includes('AI-2048-2 玩法版')
);
check(
  'noai 小包有独立青绿色图标资源',
  existsSync(join(ROOT, 'android', 'app', 'src', 'noai', 'res', 'mipmap-xxxhdpi', 'ic_launcher.png')) &&
    readFileSync(join(ROOT, 'android', 'app', 'src', 'noai', 'res', 'values', 'colors.xml'), 'utf8').includes('#52bdab')
);
const noaiManifest = readFileSync(join(ROOT, 'android', 'app', 'src', 'noai', 'AndroidManifest.xml'), 'utf8');
check(
  'noai 小包移除 AI 后台服务与通知/唤醒权限',
  noaiManifest.includes('android.permission.POST_NOTIFICATIONS') &&
    noaiManifest.includes('android.permission.FOREGROUND_SERVICE') &&
    noaiManifest.includes('android.permission.WAKE_LOCK') &&
    noaiManifest.includes('android:name=".AutoRunService"') &&
    noaiManifest.includes('tools:node="remove"')
);
check('Android 清单仍无 INTERNET 权限', !manifest.includes('android.permission.INTERNET'));

// 5. 自动演示的前台服务/息屏保护静态回归。
const mainActivity = readFileSync(
  join(ANDROID_MAIN, 'java', 'com', 'ai2048', 'workbench', 'MainActivity.java'),
  'utf8'
);
const autoService = readFileSync(
  join(ANDROID_MAIN, 'java', 'com', 'ai2048', 'workbench', 'AutoRunService.java'),
  'utf8'
);
check(
  'Android AI 自动演示具备屏幕常亮与前台服务',
  manifest.includes('android.permission.WAKE_LOCK') &&
    manifest.includes('android.permission.FOREGROUND_SERVICE_SPECIAL_USE') &&
    manifest.includes('android:name=".AutoRunService"') &&
    mainActivity.includes('FLAG_KEEP_SCREEN_ON') &&
    mainActivity.includes('startForegroundService') &&
    autoService.includes('PARTIAL_WAKE_LOCK') &&
    nativeBridge.includes('setAutoRunning')
);
check(
  'Android 自动演示通知权限按 API 33+ 动态请求',
  manifest.includes('android.permission.POST_NOTIFICATIONS') &&
    mainActivity.includes('Manifest.permission.POST_NOTIFICATIONS') &&
    mainActivity.includes('Build.VERSION_CODES.TIRAMISU')
);

console.log('');
if (failures > 0) {
  console.error(`android shell 测试失败：${failures} 项`);
  process.exit(1);
}
console.log('android shell 测试通过');
