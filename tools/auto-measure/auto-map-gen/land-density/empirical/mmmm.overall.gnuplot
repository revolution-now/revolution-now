#!/usr/bin/env -S gnuplot -p
set datafile separator comma

$CSVData << EOF
"density","frequency"
"0.17","0.05"
"0.19","0.45"
"0.2","2.1"
"0.21","7.8"
"0.22","19.2"
"0.23","23.2"
"0.24","22.65"
"0.25","16.05"
"0.26","6.6"
"0.27","1.6"
"0.28","0.25"
"0.29","0.05"
EOF

outfile = system( "mktemp /tmp/gnuplot-XXXXXX.png" )

set term png size 1920,1200 font "Fira Sans,14"
set output outfile

set title "Overall Land Density (empirical) (mmmm) [2000]"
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
