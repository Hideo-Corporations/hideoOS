Object subclass: #HideoMemoryDumpAttributes
    instanceVariableNames: 'vgaBufferAddress vgaWidth vgaHeight bytesPerRow dumpStartAddress dumpEndAddress faultTriggerCode cpuRegisters memoryRegions snapshotRingBuffer'
    classVariableNames: 'DefaultVGABuffer MaxSnapshots'
    poolDictionaries: ''
    category: 'HideoOS-Diagnostics'!

!HideoMemoryDumpAttributes class methodsFor: 'initialization'!
initialize
    "Set default hardware constants for hideoOS MemoryDump mode."
    DefaultVGABuffer := 16rB8000.
    MaxSnapshots := 16.! !

!HideoMemoryDumpAttributes methodsFor: 'initialization'!
initialize
    super initialize.
    vgaBufferAddress := DefaultVGABuffer ifNil: [ 16rB8000 ].
    vgaWidth := 80.
    vgaHeight := 25.
    bytesPerRow := 16.
    dumpStartAddress := 16r00100000.
    dumpEndAddress := 16r001FFFFF.
    faultTriggerCode := 0.
    cpuRegisters := Dictionary new.
    memoryRegions := OrderedCollection new.
    snapshotRingBuffer := OrderedCollection new.
    self initializeDefaultRegisters.!

initializeDefaultRegisters
    "Initialize x86 CPU register attributes."
    #(eax ebx ecx edx esi edi ebp esp eip eflags cs ds es fs gs ss cr0 cr2 cr3)
        do: [ :reg | cpuRegisters at: reg put: 0 ].! !

!HideoMemoryDumpAttributes methodsFor: 'accessing'!
vgaBufferAddress
    ^ vgaBufferAddress!

vgaBufferAddress: anAddress
    vgaBufferAddress := anAddress!

vgaWidth
    ^ vgaWidth!

vgaWidth: anInteger
    vgaWidth := anInteger!

vgaHeight
    ^ vgaHeight!

vgaHeight: anInteger
    vgaHeight := anInteger!

bytesPerRow
    ^ bytesPerRow!

bytesPerRow: anInteger
    bytesPerRow := anInteger!

dumpStartAddress
    ^ dumpStartAddress!

dumpStartAddress: anAddress
    dumpStartAddress := anAddress!

dumpEndAddress
    ^ dumpEndAddress!

dumpEndAddress: anAddress
    dumpEndAddress := anAddress!

faultTriggerCode
    ^ faultTriggerCode!

faultTriggerCode: aCode
    faultTriggerCode := aCode!

cpuRegisters
    ^ cpuRegisters!

memoryRegions
    ^ memoryRegions!

snapshotRingBuffer
    ^ snapshotRingBuffer! !

!HideoMemoryDumpAttributes methodsFor: 'attributes management'!
setRegister: aSymbol value: anInteger
    cpuRegisters at: aSymbol put: anInteger.!

registerValue: aSymbol
    ^ cpuRegisters at: aSymbol ifAbsent: [ 0 ].!

addMemoryRegionNamed: aName start: startAddr end: endAddr flags: flagString

    | region |
    region := Dictionary new.
    region
        at: #name put: aName;
        at: #start put: startAddr;
        at: #end put: endAddr;
        at: #flags put: flagString.
    memoryRegions add: region.!

recordSnapshot: aByteArray atAddress: anAddress

    | entry limit |
    limit := MaxSnapshots ifNil: [ 16 ].
    snapshotRingBuffer size >= limit ifTrue: [
        snapshotRingBuffer removeFirst.
    ].
    entry := Dictionary new.
    entry
        at: #address put: anAddress;
        at: #bytes put: aByteArray;
        at: #faultCode put: faultTriggerCode.
    snapshotRingBuffer addLast: entry.! !

!HideoMemoryDumpAttributes methodsFor: 'formatting'!
hexStringFor: anInteger width: padWidth

    | hex |
    hex := anInteger printStringBase: 16.
    [ hex size < padWidth ] whileTrue: [ hex := '0', hex ].
    ^ '0x', hex!

printSummaryOn: aStream
    aStream
        nextPutAll: '=== hideoOS MemoryDump Attributes ==='; cr;
        nextPutAll: 'VGA Buffer: '; nextPutAll: (self hexStringFor: vgaBufferAddress width: 8); cr;
        nextPutAll: 'Dimensions: '; print: vgaWidth; nextPutAll: 'x'; print: vgaHeight; cr;
        nextPutAll: 'Dump Range: '; nextPutAll: (self hexStringFor: dumpStartAddress width: 8);
        nextPutAll: ' - '; nextPutAll: (self hexStringFor: dumpEndAddress width: 8); cr;
        nextPutAll: 'Fault Code: '; nextPutAll: (self hexStringFor: faultTriggerCode width: 4); cr;
        nextPutAll: 'Regions Tracked: '; print: memoryRegions size; cr;
        nextPutAll: 'Snapshots Buffered: '; print: snapshotRingBuffer size; cr.! !

HideoMemoryDumpAttributes initialize!
