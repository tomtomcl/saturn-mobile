from pathlib import Path
import json
root=Path(__file__).resolve().parent
def quote(x):return json.dumps(str(x))
def ident(n):return f'{n:024X}'
P,T,PRODUCT,GRP,PRODS,FWGRP,SOURCES,RES,FRAMEWORKS,CONFIGP,CONFIGT,PD,PR,TD,TR=(ident(x) for x in range(1,16))
objects={}
refs=[];source_build=[];resource_build=[];fwbuild=[];fwrefs=[];n=30
def file(path,typ,kind=None,framework=False):
 global n
 r=ident(n);n+=1
 objects[r]=f'{{isa = PBXFileReference; lastKnownFileType = {typ}; path = {quote(path)}; sourceTree = {"SDKROOT" if framework else quote("<group>")}; }}'
 (fwrefs if framework else refs).append(r)
 if kind is not None:
  b=ident(n);n+=1;objects[b]=f'{{isa = PBXBuildFile; fileRef = {r}; }}';kind.append(b)
for file_path,typ in [('App/Main.mm','sourcecode.cpp.objcpp'),('Core/saturn.cpp','sourcecode.cpp.cpp'),('Core/state.cpp','sourcecode.cpp.cpp'),('Core/studio.cpp','sourcecode.cpp.cpp')]:file(file_path,typ,source_build)
for p in sorted((root/'Core').glob('*.hpp')):file(str(p.relative_to(root)),'sourcecode.cpp.h')
file('App/Info.plist','text.plist.xml')
file('Resources/Assets','folder',resource_build);file('Resources/Presets','folder',resource_build);file('Resources/Assets.xcassets','folder.assetcatalog',resource_build)
for fw in ['UIKit','AVFoundation','CoreMIDI','UniformTypeIdentifiers','Foundation','CoreGraphics']:file(f'System/Library/Frameworks/{fw}.framework','wrapper.framework',fwbuild,True)
def arr(ids):return '( '+', '.join(ids)+', )' if ids else '()'
objects[PRODUCT]='{isa = PBXFileReference; explicitFileType = wrapper.application; path = "Saturn Mobile.app"; sourceTree = BUILT_PRODUCTS_DIR; }'
objects[PRODS]=f'{{isa = PBXGroup; children = {arr([PRODUCT])}; name = Products; sourceTree = "<group>"; }}'
objects[FWGRP]=f'{{isa = PBXGroup; children = {arr(fwrefs)}; name = Frameworks; sourceTree = "<group>"; }}'
objects[GRP]=f'{{isa = PBXGroup; children = {arr(refs+[FWGRP,PRODS])}; sourceTree = "<group>"; }}'
for id_,kind,files in [(SOURCES,'PBXSourcesBuildPhase',source_build),(RES,'PBXResourcesBuildPhase',resource_build),(FRAMEWORKS,'PBXFrameworksBuildPhase',fwbuild)]:objects[id_]=f'{{isa = {kind}; buildActionMask = 2147483647; files = {arr(files)}; runOnlyForDeploymentPostprocessing = 0; }}'
objects[T]=f'{{isa = PBXNativeTarget; buildConfigurationList = {CONFIGT}; buildPhases = {arr([SOURCES,FRAMEWORKS,RES])}; buildRules = (); dependencies = (); name = "Saturn Mobile"; productName = "Saturn Mobile"; productReference = {PRODUCT}; productType = "com.apple.product-type.application"; }}'
def settings(data):
 return '{ '+' '.join(f'{k} = {quote(v)};' for k,v in data.items())+' }'
common={'CLANG_ENABLE_MODULES':'YES','CLANG_ENABLE_OBJC_ARC':'YES','CLANG_CXX_LANGUAGE_STANDARD':'c++17','CLANG_CXX_LIBRARY':'libc++','IPHONEOS_DEPLOYMENT_TARGET':'17.0','SDKROOT':'iphoneos','TARGETED_DEVICE_FAMILY':'1,2'}
target={'PRODUCT_BUNDLE_IDENTIFIER':'com.orbitinstruments.saturnmobile','PRODUCT_NAME':'Saturn Mobile','INFOPLIST_FILE':'App/Info.plist','CODE_SIGN_STYLE':'Automatic','DEVELOPMENT_TEAM':'','ASSETCATALOG_COMPILER_APPICON_NAME':'AppIcon','SUPPORTED_PLATFORMS':'iphoneos iphonesimulator','GENERATE_INFOPLIST_FILE':'NO'}
for id_,name,ss in [(PD,'Debug',common|{'GCC_OPTIMIZATION_LEVEL':'2','DEBUG_INFORMATION_FORMAT':'dwarf'}),(PR,'Release',common|{'GCC_OPTIMIZATION_LEVEL':'3','DEBUG_INFORMATION_FORMAT':'dwarf-with-dsym'}),(TD,'Debug',target),(TR,'Release',target)]:objects[id_]=f'{{isa = XCBuildConfiguration; buildSettings = {settings(ss)}; name = {name}; }}'
for id_,d,r in [(CONFIGP,PD,PR),(CONFIGT,TD,TR)]:objects[id_]=f'{{isa = XCConfigurationList; buildConfigurations = {arr([d,r])}; defaultConfigurationIsVisible = 0; defaultConfigurationName = Release; }}'
objects[P]=f'{{isa = PBXProject; attributes = {{LastUpgradeCheck = 2600; TargetAttributes = {{{T} = {{CreatedOnToolsVersion = 26.0; }}; }}; }}; buildConfigurationList = {CONFIGP}; compatibilityVersion = "Xcode 14.0"; developmentRegion = en; hasScannedForEncodings = 0; knownRegions = (en, Base); mainGroup = {GRP}; productRefGroup = {PRODS}; projectDirPath = ""; projectRoot = ""; targets = {arr([T])}; }}'
(root/'SaturnMobile.xcodeproj/project.pbxproj').write_text('// !$*UTF8*$!\n{ archiveVersion = 1; classes = {}; objectVersion = 56; objects = {\n'+'\n'.join(f'{k} = {v};' for k,v in objects.items())+'\n}; rootObject = '+P+'; }\n')
scheme=root/'SaturnMobile.xcodeproj/xcshareddata/xcschemes';scheme.mkdir(parents=True,exist_ok=True)
ref=f'<BuildableReference BuildableIdentifier="primary" BlueprintIdentifier="{T}" BuildableName="Saturn Mobile.app" BlueprintName="Saturn Mobile" ReferencedContainer="container:SaturnMobile.xcodeproj"/>'
(scheme/'Saturn Mobile.xcscheme').write_text(f'<?xml version="1.0" encoding="UTF-8"?><Scheme LastUpgradeVersion="2600" version="1.7"><BuildAction parallelizeBuildables="YES" buildImplicitDependencies="YES"><BuildActionEntries><BuildActionEntry buildForTesting="YES" buildForRunning="YES" buildForProfiling="YES" buildForArchiving="YES" buildForAnalyzing="YES">{ref}</BuildActionEntry></BuildActionEntries></BuildAction><LaunchAction buildConfiguration="Debug" selectedDebuggerIdentifier="Xcode.DebuggerFoundation.Debugger.LLDB" selectedLauncherIdentifier="Xcode.DebuggerFoundation.Launcher.LLDB" launchStyle="0" useCustomWorkingDirectory="NO" ignoresPersistentStateOnLaunch="NO" debugDocumentVersioning="YES"><BuildableProductRunnable runnableDebuggingMode="0">{ref}</BuildableProductRunnable></LaunchAction><ProfileAction buildConfiguration="Release"><BuildableProductRunnable runnableDebuggingMode="0">{ref}</BuildableProductRunnable></ProfileAction><AnalyzeAction buildConfiguration="Debug"/><ArchiveAction buildConfiguration="Release" revealArchiveInOrganizer="YES"/></Scheme>')
