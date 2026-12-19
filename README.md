# MaxMSP BLE

A BLE Object for [Cycling 74's Max](https://cycling74.com/downloads) and [Miller Puckette's PureData](https://puredata.info/downloads/pure-data).

## Install

### Max

Add [the `max-ble` folder](https://github.com/mhamilt/maxmsp-ble/releases/download/0.1-alpha.6/max-ble.zip) to your Max user folder `~/Documents/Max <Version>/Packages`. e.g. `~/Documents/Max 9/Packages`

### PureData

Add [the `pd_ble` folder]() to your Pd user externals folder `~/Documents/Pd/externals`.

## Building

### Xcode

All things being well, you should be able to [open and build the Xcode project directly from this repo](xcode://clone?repo=https%3A%2F%2Fgithub.com%2Fmhamilt%2Fmaxmsp-ble)

The Xcode project performs a couple of extra steps under the hood. These steps live in different locations and are listed below

-   The `.mxo` builds to `max-package/max-ble/externals` which lives in this repository
    -   `max-package/max-ble/externals` is contain in the environment `$DSTROOT`
    -   `$DSTROOT` is defined within [`src/maxmspsdk.xcconfig`](src/maxmspsdk.xcconfig)
-   A post-build script in Build Phases performs the folowing steps
-   `.mxo` is signed
-   the package in [`max-package`](max-package/) is copied to the user max directory `~/Documents/Max 9/Packages/`
-   the package in [`max-package`](max-package/) is zipped in the same directory ready for upload as a release or for distribution.

You can edit the `Max Install` and `PD Install`  Build scripts in Build Phases to match your own requirements.

### Visual Studio

The Visual Studio Solution tracks the projects in the `vs` directory. You can [open and build the solution directly from the repository](git-client://clone?repo=https%3A%2F%2Fgithub.com%2Fmhamilt%2Fmaxmsp-ble)

The `max-ble.vcxproj` builds the `.mxe` and `.mxe64` directly to the directory `%UserProfile%\Documents\Max 8\Externals\`. The build destination is defined in the [`vs/maxmsp-ble/max_extern_common.props`](vs/maxmsp-ble/max_extern_common.props) file under the `OutDir` tag.

### Change the Max SDK Version

You can change the max-sdk version with `git checkout`:

```sh
cd max-sdk-base
git checkout v1.0.0
```

You can check the [`max-sdk-base` releases for more tags](https://github.com/Cycling74/max-sdk-base).

### Change the PureData Version

In the `./src/macos/pdsdk.xcconfig` file, change `PD_ROOT` to the correct path to your version of PureData.

e.g. `/Applications/Pd-0.55-0.app`

* * *

## Usage

For usage of the external, see the package [README](max-package/max-ble/README.md) or the object reference page in Max.

* * *

## Contribution

If you have any suggestions on interface or functionality, please feel free to [flag an issue](https://github.com/mhamilt/maxmsp-ble/issues/new)
