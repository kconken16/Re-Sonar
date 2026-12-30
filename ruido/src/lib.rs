// DeepFilterNet 3 sin hilos propios: 480 muestras a 48 kHz por llamada. Si algo falla devuelve error en vez de cerrar el programa.
use df::tract::{DfParams, DfTract, RuntimeParams};
use ndarray::{ArrayView2, ArrayViewMut2};
use std::panic::{catch_unwind, AssertUnwindSafe};
#[no_mangle]
pub extern "C" fn ruido_crear() -> *mut DfTract {
    catch_unwind(|| match DfTract::new(DfParams::default(), &RuntimeParams::default_with_ch(1)) {
        Ok(d) if d.hop_size == 480 && d.sr == 48000 => Box::into_raw(Box::new(d)),
        _ => std::ptr::null_mut(),
    }).unwrap_or(std::ptr::null_mut())
}
/// # Safety
/// `d` viene de `ruido_crear`; `x` e `y` apuntan a 480 muestras
#[no_mangle]
pub unsafe extern "C" fn ruido_pasar(d: *mut DfTract, x: *const f32, y: *mut f32, lim: f32, extra: f32) -> i32 {
    if d.is_null() { return 1; }
    catch_unwind(AssertUnwindSafe(|| {
        let d = &mut *d;
        d.set_atten_lim(lim);
        d.set_pf_beta(extra);
        let i = ArrayView2::from_shape_ptr((1, 480), x);
        let o = ArrayViewMut2::from_shape_ptr((1, 480), y);
        d.process(i, o).map(|_| 0).unwrap_or(2)
    })).unwrap_or(3)
}
/// # Safety
/// `d` viene de `ruido_crear` y no se vuelve a usar
#[no_mangle]
pub unsafe extern "C" fn ruido_borrar(d: *mut DfTract) { if !d.is_null() { drop(Box::from_raw(d)); } }
