import Foundation
import Vision
let url=URL(fileURLWithPath:CommandLine.arguments[1])
let req=VNDetectBarcodesRequest()
try VNImageRequestHandler(url:url).perform([req])
let values=(req.results ?? []).compactMap{$0.payloadStringValue}
precondition(values==["https://oscillune.github.io"])
print("PASS native screenshot QR decoded: \(values[0])")
