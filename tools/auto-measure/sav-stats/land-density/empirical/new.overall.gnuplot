#!/usr/bin/env -S gnuplot -p
set datafile separator comma

$CSVData << EOF
"density","frequency"
"0.1","0.05"
"0.11","1.4"
"0.12","2.65"
"0.13","1.45"
"0.14","0.65"
"0.15","0.85"
"0.16","1.65"
"0.17","2.25"
"0.18","3.6"
"0.19","3.3"
"0.2","1.95"
"0.21","1.15"
"0.22","2.35"
"0.23","3.45"
"0.24","4.75"
"0.25","4.65"
"0.26","3.55"
"0.27","3.2"
"0.28","3.7"
"0.29","5.4"
"0.3","6.45"
"0.31","4.9"
"0.32","4.5"
"0.33","3.85"
"0.34","3.45"
"0.35","4.15"
"0.36","3.15"
"0.37","2.6"
"0.38","3.0"
"0.39","2.4"
"0.4","2.8"
"0.41","1.9"
"0.42","1.6"
"0.43","1.1"
"0.44","0.95"
"0.45","0.95"
"0.46","0.2"
"0.47","0.05"
EOF

outfile = system( "mktemp /tmp/gnuplot-XXXXXX.png" )

set term png size 1920,1200 font "Fira Sans,14"
set output outfile

set title "Overall Land Density (empirical) (new) [2000]"
set key outside right
set grid
set xlabel "density"
set ylabel "frequency"
set key autotitle columnhead
set xrange [0:0.5]
set yrange [0:*]
plot for [col=2:*] $CSVData using 1:col with lines lw 3

set output
system sprintf( "eog --fullscreen '%s' >/dev/null 2>&1 &", outfile )
