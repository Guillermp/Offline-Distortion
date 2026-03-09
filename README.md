# Gain Effects (Offline Implementation)

Non-linear distortion effects are commonly divided into:
- **Overdrive**: Mild non-linearity with a gradual transition into saturation.
- **Distortion**: Stronger saturation affecting a larger portion of the signal amplitude range.
- **Fuzz**: Extreme clipping often approaching square-wave behavior, sometimes with bias shifts or rectification effects.

## Characteristic Curve

The input-output relationship is specified by the characteristic curve. Normally, it is assumed that this curve/function does not change over time (memoryless), which is an approximation to how analog distortion works. 

The non-linearity of the characteristic curve is responsible for generating new frequency components that were not present in the original signal.

In overdrive, depending on if the transition from linearity to non-linearity is rough or smooth we talk about **hard** or **soft clipping**. Hard clipping = rougher distortion. Also **input gain** is important since if the signal is stronger it means that more signal will fall into the non-linear region, meaning more distortion.



## Understanding Distortion

### Frequency domain effects

> Assumption: These symmetry properties strictly apply to static, memoryless nonlinearities excited by zero-mean signals.

The new frequences that the effect creates can either be harmonically related or not. Therefore, we will dive in the two types of processes that produce distortion:
- **Harmonic Distortion** *(looking at one tone $f$)*: creation of harmonically related frequencies
    - Characteristic curve properties:
        - Symmetry:
            - Odd symmetric function: produces odd harmonics ($3f,5f,7f,...$)
            - Even symmetric function: produces even harmonics ($2f,4f,6f,8f,...$)
        - Asymmetry: produces odd and even hearmonics
            - Special case: rectification
                - Full wave rectification: the fundamental is removed and replaced by a strong $2f$.
                - Half wave rectification: an average between the original and the full wave rectified version. It therefore contains both the fundamental $f$ and its octave $2f$

- **Indtermodulation Distortion** *(looking at the interaction of tones)*: creation of tones of the form $nf \pm mf$, which are generally not integer multiples of either input frequency and therefore are not harmonically related in most practical cases. It appears from the interaction of tones after going through the non-linear function. 


> Note about symmetry:
> - Odd symmetry: $f(-x) = -f(x)$
> - Even symmetry: $f(-x) = f(x)$

## Implementation

### Dealing with Aliasing

Since non-linear functions generate infinitely many harmonics, components above Nyquist will alias in digital systems.

To deal with this issue, the following procedure is typically implemented:

1. Oversample the input signal by a factor $L$.
2. Apply the non-linear characteristic curve at the higher sampling rate.
3. Apply a low-pass filter with cutoff at the original Nyquist frequency.
4. Downsample back to the original sampling rate.

> Sometimes the input signal is filtered before applying the non-linear characteristic curve to reduce the contribution of the intermodulation distortion.

Oversampling temporarily increases the Nyquist frequency, allowing more harmonics to be generated correctly before folding occurs. Harmonics that exceed the original Nyquist frequency are then removed by the low-pass filter prior to downsampling. This prevents those components from aliasing into the audible band.

>After sampling at $f_s$, frequencies become periodic with period $f_s$, i.e.,
>$$
f \equiv f + k f_s$$
>where $k \in \mathbb{Z}$.
>All frequencies are then folded into the baseband interval
>$$
\left[0, \frac{f_s}{2}\right]$$

To find the aliased frequency: 
$$
f_{\text{alias}} =
\left|
f - f_s \cdot
\operatorname{round}\!\left(\frac{f}{f_s}\right)
\right|
$$


#### Numerical Example

Assume:

Original sampling rate: $f_s = 48 \text{ kHz}$

Original Nyquist frequency:$
f_N = \frac{f_s}{2} = 24 \text{ kHz}
$

Now oversample by a factor of 4:$
f_s^{(os)} = 192 \text{ kHz}
$

Internal Nyquist frequency:$
f_N^{(os)} = 96 \text{ kHz}$

Suppose distortion generates a harmonic at:$
f = 130 \text{ kHz}$

---

Now aliasing occurs relative to the oversampled rate:

$$
f_{\text{alias}} = |130 - 192| = 62 \text{ kHz}
$$

62 kHz lies below the internal Nyquist (96 kHz), so it remains at 62 kHz inside the oversampled domain.

Before downsampling, we apply a low-pass filter at 24 kHz.

Since:

$$
62 \text{ kHz} > 24 \text{ kHz}
$$

that component is removed.

Therefore it never folds into the audible band after downsampling.

---

**Key Insight**

Oversampling does not eliminate harmonics above the internal Nyquist frequency.  
Instead, it ensures that harmonics are generated correctly at a higher sampling rate and allows out-of-band components to be removed before downsampling, thereby preventing audible aliasing.

## Common parameters
- Characteristic curve
- Input gain
- Output gain
- Tone knob: this adjust the cutoff frequency of a low-pass filter at the output.

## Future steps:
- Real-Time implementation
