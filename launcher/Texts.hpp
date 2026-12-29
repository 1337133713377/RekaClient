#pragma once

/// Everything that the launcher says, in the language of Windows (French, or English for all the others).
struct Texts {
    const wchar_t* play;
    const wchar_t* activate;
    const wchar_t* working;
    const wchar_t* activated;

    const wchar_t* closed;
    const wchar_t* waiting;
    const wchar_t* open;
    const wchar_t* loading;
    const wchar_t* inside;
    const wchar_t* otherClient;
    const wchar_t* noAccess;
    const wchar_t* cannotStart;
    const wchar_t* failed;

    const wchar_t* lightTitle;
    const wchar_t* lightOff;
    const wchar_t* lightOn;
    const wchar_t* lightGameOpen;
    const wchar_t* lightNeverStarted;
    const wchar_t* lightFailed;

    const wchar_t* folder;
    const wchar_t* source;
    const wchar_t* notice;

    static const Texts& get();
};
