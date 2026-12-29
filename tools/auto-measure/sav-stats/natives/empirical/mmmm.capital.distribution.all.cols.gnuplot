#!/usr/bin/env -S gnuplot -p
set datafile separator comma

$CSVData << EOF
"x","total"
"1","0.0"
"2","0.0"
"3","0.0"
"4","0.0"
"5","0.0"
"6","0.0"
"7","0.0"
"8","0.034875"
"9","0.0364375"
"10","0.033125"
"11","0.0295625"
"12","0.023375"
"13","0.0231875"
"14","0.02175"
"15","0.0215"
"16","0.0198125"
"17","0.01775"
"18","0.017875"
"19","0.0171875"
"20","0.0195625"
"21","0.0203125"
"22","0.0203125"
"23","0.0209375"
"24","0.0224375"
"25","0.0251875"
"26","0.0225"
"27","0.025375"
"28","0.025"
"29","0.0241875"
"30","0.0250625"
"31","0.02025"
"32","0.0215625"
"33","0.0213125"
"34","0.01925"
"35","0.021375"
"36","0.0181875"
"37","0.017875"
"38","0.0178125"
"39","0.0190625"
"40","0.01925"
"41","0.0206875"
"42","0.0219375"
"43","0.02275"
"44","0.0240625"
"45","0.025625"
"46","0.0281875"
"47","0.0280625"
"48","0.030375"
"49","0.031375"
"50","0.0236875"
"51","0.0"
"52","0.0"
"53","0.0"
"54","0.0"
"55","0.0"
"56","0.0"
EOF

outfile = system( "mktemp /tmp/gnuplot-XXXXXX.png" )

set term png size 1920,1200 font "Fira Sans,14"
set output outfile

set title "Capital Settlement Distribution by Column (empirical) (mmmm) [2000]"
set key outside right
set grid
set xlabel "X"
set ylabel "Fraction per Column"
set key autotitle columnhead
set xrange [1:56]
set yrange [0:.1]
plot for [col=2:*] $CSVData using 1:col with lines lw 3

set output
system sprintf( "eog --fullscreen '%s' >/dev/null 2>&1 &", outfile )
