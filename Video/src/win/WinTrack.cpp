// Plays one chosen audio stream of a source. IMFMediaEngineEx::ApplyStreamSelections is the documented way, but after the default
// audio stream is deselected the engine crashes in its own code at the next frame (Windows 11 26300, playing or paused, in any
// order of calls). So the engine gets a source that has only the wanted audio stream, through its extension interface.
#include "Win.h"

namespace vid {
using Microsoft::WRL::ClassicCom;
using Microsoft::WRL::RuntimeClass;
using Microsoft::WRL::RuntimeClassFlags;

class OneAudioSource : public RuntimeClass<RuntimeClassFlags<ClassicCom>, IMFMediaSource, IMFGetService> {
public:
    OneAudioSource(ComPtr<IMFMediaSource> source, DWORD audio) : in_(std::move(source)), audio_(audio) {}
    STDMETHODIMP GetEvent(DWORD flags, IMFMediaEvent** e) override { return in_->GetEvent(flags, e); }
    STDMETHODIMP BeginGetEvent(IMFAsyncCallback* c, IUnknown* s) override { return in_->BeginGetEvent(c, s); }
    STDMETHODIMP EndGetEvent(IMFAsyncResult* r, IMFMediaEvent** e) override { return in_->EndGetEvent(r, e); }
    STDMETHODIMP QueueEvent(MediaEventType t, REFGUID g, HRESULT hr, const PROPVARIANT* v) override { return in_->QueueEvent(t, g, hr, v); }
    STDMETHODIMP GetCharacteristics(DWORD* c) override { return in_->GetCharacteristics(c); }
    STDMETHODIMP Stop() override { return in_->Stop(); }
    STDMETHODIMP Pause() override { return in_->Pause(); }
    STDMETHODIMP Shutdown() override { return in_->Shutdown(); }
    STDMETHODIMP GetService(REFGUID service, REFIID id, void** out) override {
        ComPtr<IMFGetService> g;
        return SUCCEEDED(in_.As(&g)) ? g->GetService(service, id, out) : MF_E_UNSUPPORTED_SERVICE;
    }
    STDMETHODIMP CreatePresentationDescriptor(IMFPresentationDescriptor** out) override {
        if (!out) return E_POINTER;
        *out = nullptr;
        ComPtr<IMFPresentationDescriptor> all, one;
        DWORD n = 0;
        HRESULT hr = in_->CreatePresentationDescriptor(&all);
        if (SUCCEEDED(hr)) hr = all->GetStreamDescriptorCount(&n);
        std::vector<ComPtr<IMFStreamDescriptor>> kept;
        for (DWORD i = 0; SUCCEEDED(hr) && i < n; ++i) {
            BOOL selected = FALSE;
            GUID major = GUID_NULL;
            ComPtr<IMFStreamDescriptor> d;
            ComPtr<IMFMediaTypeHandler> h;
            hr = all->GetStreamDescriptorByIndex(i, &selected, &d);
            if (SUCCEEDED(hr)) hr = d->GetMediaTypeHandler(&h);
            if (SUCCEEDED(hr)) hr = h->GetMajorType(&major);
            if (SUCCEEDED(hr) && (major == MFMediaType_Audio ? i == audio_ : selected != FALSE)) kept.push_back(d);
        }
        std::vector<IMFStreamDescriptor*> list;
        for (auto& d : kept) list.push_back(d.Get());
        if (SUCCEEDED(hr)) hr = mediaApi().CreatePresentationDescriptor(DWORD(list.size()), list.data(), &one);
        if (SUCCEEDED(hr)) hr = all->CopyAllItems(one.Get());
        for (DWORD i = 0; SUCCEEDED(hr) && i < list.size(); ++i) hr = one->SelectStream(i);
        if (SUCCEEDED(hr)) *out = one.Detach();
        return hr;
    }
    STDMETHODIMP Start(IMFPresentationDescriptor* given, const GUID* format, const PROPVARIANT* position) override {
        if (!given) return E_INVALIDARG;
        // The real source gets a complete descriptor of its own, with the same streams selected.
        ComPtr<IMFPresentationDescriptor> all;
        DWORD n = 0, m = 0;
        HRESULT hr = in_->CreatePresentationDescriptor(&all);
        if (SUCCEEDED(hr)) hr = all->GetStreamDescriptorCount(&n);
        if (SUCCEEDED(hr)) hr = given->GetStreamDescriptorCount(&m);
        for (DWORD i = 0; SUCCEEDED(hr) && i < n; ++i) {
            BOOL ignored = FALSE, wanted = FALSE;
            DWORD id = 0;
            ComPtr<IMFStreamDescriptor> d;
            hr = all->GetStreamDescriptorByIndex(i, &ignored, &d);
            if (SUCCEEDED(hr)) hr = d->GetStreamIdentifier(&id);
            for (DWORD j = 0; SUCCEEDED(hr) && j < m && !wanted; ++j) {
                BOOL selected = FALSE;
                DWORD other = 0;
                ComPtr<IMFStreamDescriptor> g;
                hr = given->GetStreamDescriptorByIndex(j, &selected, &g);
                if (SUCCEEDED(hr)) hr = g->GetStreamIdentifier(&other);
                wanted = SUCCEEDED(hr) && selected && other == id;
            }
            if (SUCCEEDED(hr)) hr = wanted ? all->SelectStream(i) : all->DeselectStream(i);
        }
        return SUCCEEDED(hr) ? in_->Start(all.Get(), format, position) : hr;
    }

private:
    ComPtr<IMFMediaSource> in_;
    DWORD audio_;
};

class SourceExtension : public RuntimeClass<RuntimeClassFlags<ClassicCom>, IMFMediaEngineExtension> {
public:
    explicit SourceExtension(ComPtr<IMFMediaSource> s) : source_(std::move(s)) {}
    STDMETHODIMP CanPlayType(BOOL, BSTR, MF_MEDIA_ENGINE_CANPLAY* answer) override { *answer = MF_MEDIA_ENGINE_CANPLAY_PROBABLY; return S_OK; }
    STDMETHODIMP BeginCreateObject(BSTR, IMFByteStream*, MF_OBJECT_TYPE type, IUnknown** cookie, IMFAsyncCallback* callback, IUnknown* state) override {
        if (cookie) *cookie = nullptr;
        if (type != MF_OBJECT_MEDIASOURCE) return MF_E_UNEXPECTED;  // the engine asks for a byte stream first
        ComPtr<IMFAsyncResult> r;
        HRESULT hr = mediaApi().CreateAsyncResult(source_.Get(), callback, state, &r);
        if (SUCCEEDED(hr)) hr = r->SetStatus(S_OK);
        return SUCCEEDED(hr) ? mediaApi().InvokeCallback(r.Get()) : hr;
    }
    STDMETHODIMP CancelObjectCreation(IUnknown*) override { return MF_E_UNEXPECTED; }
    STDMETHODIMP EndCreateObject(IMFAsyncResult* r, IUnknown** out) override {
        HRESULT hr = r->GetStatus();
        return SUCCEEDED(hr) ? r->GetObject(out) : hr;
    }

private:
    ComPtr<IMFMediaSource> source_;
};

ComPtr<IMFMediaSource> withOneAudio(ComPtr<IMFMediaSource> source, DWORD audioStream) { return Microsoft::WRL::Make<OneAudioSource>(std::move(source), audioStream); }
ComPtr<IUnknown> extensionFor(ComPtr<IMFMediaSource> source) {
    ComPtr<IUnknown> u;
    Microsoft::WRL::Make<SourceExtension>(std::move(source)).As(&u);
    return u;
}

}  // namespace vid
