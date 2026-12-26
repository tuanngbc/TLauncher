#![windows_subsystem = "windows"]

// Only the on-demand Win32 tools are linked here. This executable never
// initializes the wallpaper, Dock, tray, startup tasks or legacy singleton.
#[path = "mini_tools/screen.rs"]
mod screen;
#[path = "mini_tools/editor.rs"]
mod editor;
#[path = "mini_tools/recorder.rs"]
mod recorder;

mod desktop {
    pub fn wide(s: &str) -> Vec<u16> {
        s.encode_utf16().chain(std::iter::once(0)).collect()
    }
}
mod lock {
    pub fn data_dir() -> std::path::PathBuf {
        crate::capture_root(std::env::var_os("TLAUNCHER_NATIVE_TRIAL_DIR"),std::env::var_os("LOCALAPPDATA")).unwrap_or_default()
    }
}
use desktop::wide;
use std::path::PathBuf;
use std::sync::OnceLock;
use windows_sys::Win32::{Foundation::*, UI::WindowsAndMessaging::*};
static OUTPUT: OnceLock<PathBuf> = OnceLock::new();
fn diagnostic(text: &str) {
    use std::io::Write;
    if let Some(path)=std::env::var_os("TDESK_CAPTURE_DIAGNOSTIC") {
        if let Ok(mut file)=std::fs::OpenOptions::new().create(true).append(true).open(path) {let _=writeln!(file,"pid={} {text}",std::process::id());}
    }
}

// Same two execution modes as the native host. An explicit but invalid TEST
// identity must never fall through to the production profile.
fn capture_root(trial: Option<std::ffi::OsString>, local: Option<std::ffi::OsString>) -> Option<PathBuf> {
    use std::os::windows::fs::MetadataExt;
    let isolated=trial.is_some();
    let root=if let Some(path)=trial {PathBuf::from(path)} else {PathBuf::from(local?).join("TDesk").join("Profile")};
    if !root.is_absolute() || !root.is_dir() || root.components().any(|c| matches!(c,std::path::Component::ParentDir|std::path::Component::CurDir)) {return None}
    for parent in root.ancestors() {
        let meta=std::fs::symlink_metadata(parent).ok()?;
        if meta.file_attributes() & 0x400 != 0 {return None}
    }
    if isolated {
        if !root.file_name()?.to_str()?.starts_with("tlauncher-native-trial-") {return None}
        let marker=root.join(".tlauncher-native-trial");
        if std::fs::symlink_metadata(&marker).ok()?.file_attributes() & 0x400 != 0 ||
           std::fs::read(marker).ok()?.as_slice()!=b"tlauncher-native isolated profile v1\n" {return None}
    }
    Some(root)
}

fn main() {
    let args: Vec<_> = std::env::args_os().collect();
    let Some(mode) = args.get(1).and_then(|s| s.to_str()).filter(|s| matches!(*s, "capture" | "record")) else { return };
    let root = lock::data_dir();
    diagnostic(&format!("mode={mode} valid_root={} trial={:?} local={:?}",root.is_absolute(),std::env::var_os("TLAUNCHER_NATIVE_TRIAL_DIR"),std::env::var_os("LOCALAPPDATA")));
    if !root.is_absolute() { message("TDesk capture profile is invalid. Start capture from a valid TDesk session."); return }
    let output = args.get(4).map(PathBuf::from).filter(|p| p.is_absolute() && p.is_dir()).unwrap_or_else(|| root.join("captures"));
    let _ = OUTPUT.set(output);
    let identity=if std::env::var_os("TLAUNCHER_NATIVE_TRIAL_DIR").is_some(){root.to_string_lossy().to_lowercase()}else{"production".into()};
    let identity=identity.replace(['\\','/'],"|");
    let name = wide(&format!("Local\\TDesk.Native.Capture.{identity}.{mode}"));
    unsafe {
        let mutex = windows_sys::Win32::System::Threading::CreateMutexW(std::ptr::null(), 0, name.as_ptr());
        if mutex.is_null() { return }
        if GetLastError() == ERROR_ALREADY_EXISTS { CloseHandle(mutex); return }
        windows_sys::Win32::UI::HiDpi::SetProcessDpiAwarenessContext(windows_sys::Win32::UI::HiDpi::DPI_AWARENESS_CONTEXT_PER_MONITOR_AWARE_V2);
        let initialized = windows::Win32::System::Com::CoInitializeEx(None, windows::Win32::System::Com::COINIT_APARTMENTTHREADED).is_ok();
        diagnostic("opening actual selector");
        let result = if mode == "capture" {
            screen::select(false).and_then(|selection| match selection {
                Some((image, rect)) => editor::run(editor::Document::new(screen::crop(&image, rect)), false),
                None => Ok(()),
            })
        } else {
            let fps = if args.get(2).is_some_and(|s| s == "60") { 60 } else { 30 };
            let audio = args.get(3).is_some_and(|s| s == "audio");
            screen::select(true).and_then(|selection| match selection {
                Some((image, rect)) => { drop(image); recorder::run(rect, fps, audio) },
                None => Ok(()),
            })
        };
        diagnostic(&format!("selector result={result:?}"));
        if let Err(error) = result { message(&error); }
        if initialized { windows::Win32::System::Com::CoUninitialize(); }
        CloseHandle(mutex);
    }
}
fn output_path(kind: &str, ext: &str) -> Result<PathBuf, String> {
    let dir = OUTPUT.get().ok_or_else(|| "Capture folder unavailable".to_string())?;
    std::fs::create_dir_all(dir).map_err(|e| e.to_string())?;
    let now = std::time::SystemTime::now().duration_since(std::time::UNIX_EPOCH).map_err(|e| e.to_string())?;
    Ok(dir.join(format!("{kind}-{}-{}.{ext}", now.as_millis(), std::process::id())))
}
fn message(text: &str) {
    unsafe { MessageBoxW(std::ptr::null_mut(), wide(text).as_ptr(), wide("TDesk").as_ptr(), MB_OK | MB_ICONINFORMATION); }
}
unsafe fn loop_messages() {
    let mut message: MSG = std::mem::zeroed();
    while GetMessageW(&mut message, std::ptr::null_mut(), 0, 0) > 0 {
        TranslateMessage(&message); DispatchMessageW(&message);
    }
}

#[cfg(test)]
mod profile_tests {
    use super::*;
    #[test]
    fn production_and_trial_are_separate_and_invalid_trial_never_falls_back() {
        let base=std::env::temp_dir().join(format!("tdesk-capture-profile-{}",std::process::id()));
        let production=base.join("TDesk").join("Profile");
        let trial=base.join("tlauncher-native-trial-capture");
        std::fs::create_dir_all(&production).unwrap();std::fs::create_dir_all(&trial).unwrap();
        let local=Some(base.clone().into_os_string());
        assert_eq!(capture_root(None,local.clone()),Some(production));
        assert!(capture_root(Some(trial.clone().into_os_string()),local.clone()).is_none());
        std::fs::write(trial.join(".tlauncher-native-trial"),b"tlauncher-native isolated profile v1\n").unwrap();
        assert_eq!(capture_root(Some(trial.clone().into_os_string()),local.clone()),Some(trial));
        assert!(capture_root(Some("relative".into()),local.clone()).is_none());
        assert!(capture_root(Some("".into()),local).is_none());
        assert!(capture_root(None,None).is_none());
        std::fs::remove_dir_all(base).unwrap();
    }
}
